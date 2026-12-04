#include "dwstub/server.hpp"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <sstream>

#include "dwstub/inspect.hpp"

#include "dwstub/socket_compat.hpp"

#ifdef _WIN32
using socket_length_t = int;
#else
#include <fcntl.h>
using socket_length_t = socklen_t;
#endif

namespace dwstub
{
	namespace
	{
		int level_rank(const std::string& level)
		{
			if (level == "error") return 0;
			if (level == "warn") return 1;
			if (level == "info") return 2;
			if (level == "debug") return 3;
			return 2;
		}

		void close_socket(const int fd)
		{
			if (fd == invalid_socket) return;
#ifdef _WIN32
			::closesocket(static_cast<SOCKET>(fd));
#else
			::close(fd);
#endif
		}

		bool make_nonblocking(const socket_t fd)
		{
#ifdef _WIN32
			u_long mode = 1;
			return ::ioctlsocket(fd, FIONBIO, &mode) == 0;
#else
			const auto flags = ::fcntl(fd, F_GETFL, 0);
			return flags >= 0 && ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
		}

		std::string peer_text(const sockaddr_in& address)
		{
			char host[INET_ADDRSTRLEN]{};
			::inet_ntop(AF_INET, const_cast<in_addr*>(&address.sin_addr), host, sizeof(host));
			return std::string{host} + ":" + std::to_string(ntohs(address.sin_port));
		}

		std::string trim(const std::string& value)
		{
			const auto begin = value.find_first_not_of(" \t\r\n");
			if (begin == std::string::npos) return {};
			const auto end = value.find_last_not_of(" \t\r\n");
			return value.substr(begin, end - begin + 1);
		}
	}

	struct StubServer::Client
	{
		socket_t fd{invalid_socket};
		unsigned id{0};
		std::string peer;
		std::string buffer;
		std::size_t bytes{0};
		std::size_t frames{0};
		std::size_t reply_index{0};
		bool closed{false};
		std::ofstream raw;
	};

	StubServer::StubServer(Config config, std::ostream& log)
		: config_(std::move(config)), log_(log)
	{
	}

	StubServer::~StubServer()
	{
		for (auto& client : this->clients_)
		{
			if (!client->closed) dwstub::close_socket(client->fd);
		}
		this->clients_.clear();
		if (this->listen_socket_ != invalid_socket) dwstub::close_socket(this->listen_socket_);
		this->listen_socket_ = invalid_socket;
		delete this->capture_log_;
		this->capture_log_ = nullptr;
	}

	void StubServer::log_line(const char* level, const std::string& message)
	{
		if (level_rank(level) > level_rank(this->config_.log_level)) return;
		this->log_ << '[' << level << "] " << message << '\n';
		if (this->capture_log_ && *this->capture_log_)
		{
			*(this->capture_log_) << '[' << level << "] " << message << '\n';
		}
	}

	bool StubServer::start(std::string* error)
	{
#ifdef _WIN32
		WSADATA data{};
		if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
		{
			if (error) *error = "WSAStartup failed";
			return false;
		}
#endif

		std::error_code ec;
		std::filesystem::create_directories(this->config_.output_dir, ec);
		if (ec)
		{
			if (error) *error = "cannot create output_dir '" + this->config_.output_dir + "': " + ec.message();
			return false;
		}

		this->capture_log_ = new std::ofstream(
			std::filesystem::path(this->config_.output_dir) / "session.log", std::ios::app);
		if (!*this->capture_log_)
		{
			if (error) *error = "cannot open the capture log in '" + this->config_.output_dir + "'";
			return false;
		}

		if (!this->load_replies(error)) return false;

		sockaddr_in address{};
		address.sin_family = AF_INET;
		address.sin_port = htons(this->config_.port);
		if (::inet_pton(AF_INET, this->config_.bind_address.c_str(), &address.sin_addr) != 1)
		{
			if (error) *error = "invalid bind address '" + this->config_.bind_address + "'";
			return false;
		}

		ensure_network_stack();

		this->listen_socket_ = ::socket(AF_INET, SOCK_STREAM, 0);
		if (this->listen_socket_ == invalid_socket)
		{
			if (error) *error = "cannot create TCP socket";
			return false;
		}

		int reuse = 1;
		::setsockopt(this->listen_socket_, SOL_SOCKET, SO_REUSEADDR,
#ifdef _WIN32
		             reinterpret_cast<const char*>(&reuse),
#else
		             &reuse,
#endif
		             sizeof(reuse));

		if (::bind(this->listen_socket_, reinterpret_cast<const sockaddr*>(&address),
		           sizeof(address)) != 0)
		{
			if (error) *error = "cannot bind " + this->config_.bind_address + ":" +
			                     std::to_string(this->config_.port) + ": " + socket_error_message(last_socket_error());
			return false;
		}

		if (::listen(this->listen_socket_, 8) != 0)
		{
			if (error) *error = std::string{"cannot listen: "} + socket_error_message(last_socket_error());
			return false;
		}

		make_nonblocking(this->listen_socket_);

		sockaddr_in actual{};
		socket_length_t length = sizeof(actual);
		::getsockname(this->listen_socket_, reinterpret_cast<sockaddr*>(&actual), &length);
		this->bound_port_ = ntohs(actual.sin_port);

		this->log_line("info", "observing TCP on " + this->config_.bind_address + ":" +
		                       std::to_string(this->bound_port_));
		this->log_line("info", "capture directory: " + this->config_.output_dir);
		this->log_line("info", "no Demonware handshake is implemented; replies: " +
		                       this->config_.reply_on);
		return true;
	}

	bool StubServer::load_replies(std::string* error)
	{
		this->replies_.clear();
		if (this->config_.reply_hex_file.empty()) return true;

		std::ifstream file{this->config_.reply_hex_file};
		if (!file)
		{
			if (error) *error = "cannot open reply_hex_file '" + this->config_.reply_hex_file + "'";
			return false;
		}

		std::string line;
		std::size_t index = 0;
		while (std::getline(file, line))
		{
			++index;
			const auto cleaned = trim(line);
			if (cleaned.empty() || cleaned[0] == '#' || cleaned[0] == ';') continue;

			std::string bytes;
			if (!parse_hex(cleaned, bytes))
			{
				if (error) *error = "reply_hex_file line " + std::to_string(index) + " is not valid hex";
				return false;
			}
			if (!bytes.empty()) this->replies_.push_back(std::move(bytes));
		}

		if (this->config_.reply_on != "never" && this->replies_.empty())
		{
			if (error) *error = "reply_on is '" + this->config_.reply_on + "' but reply_hex_file has no entries";
			return false;
		}
		return true;
	}

	void StubServer::accept_clients()
	{
		for (;;)
		{
			sockaddr_in address{};
			socket_length_t length = sizeof(address);
			const auto fd = ::accept(this->listen_socket_, reinterpret_cast<sockaddr*>(&address), &length);
			if (fd == invalid_socket) return;

			make_nonblocking(fd);

			auto client = std::make_unique<Client>();
			client->fd = fd;
			client->id = ++this->next_id_;
			client->peer = peer_text(address);

			const auto path = std::filesystem::path(this->config_.output_dir) /
			                  ("conn-" + std::to_string(client->id) + ".bin");
			client->raw.open(path, std::ios::binary | std::ios::trunc);

			this->summaries_.push_back(SessionSummary{client->id, client->peer, 0, 0});
			this->log_line("info", "connection #" + std::to_string(client->id) + " from " + client->peer);
			this->log_line("info", "  raw stream: " + path.string());

			if (this->config_.reply_on == "connect") this->send_reply(*client);

			this->clients_.push_back(std::move(client));
		}
	}

	void StubServer::record(Client& client, const char* data, const std::size_t length)
	{
		if (length == 0) return;

		client.buffer.append(data, length);
		if (client.raw)
		{
			client.raw.write(data, static_cast<std::streamsize>(length));
			client.raw.flush();
		}

		const auto offset = client.bytes;
		client.bytes += length;
		this->last_bytes_ = client.buffer;

		const std::string chunk{data, length};
		if (this->capture_log_ && *this->capture_log_)
		{
			*(this->capture_log_) << "== #" << client.id << " " << length
			                      << " byte(s) at " << offset << " ==\n"
			                      << hex_dump(chunk, offset);

			const auto strings = printable_strings(chunk);
			if (!strings.empty()) *(this->capture_log_) << "[ascii]\n" << strings;

			const auto decoded = decode_stream(client.buffer, this->config_.max_frame_bytes);
			for (std::size_t i = client.frames; i < decoded.frames.size(); ++i)
			{
				const auto& frame = decoded.frames[i];
				*(this->capture_log_) << "[frame] size=" << frame.declared_size
				                      << " encrypted=" << (frame.encrypted ? 1 : 0)
				                      << " type=" << static_cast<unsigned>(frame.type)
				                      << " total=" << frame.total_bytes;
				if (frame.encrypted)
				{
					*(this->capture_log_) << " seed=0x" << std::hex << frame.seed << std::dec
					                      << " checksum=0x" << std::hex << frame.checksum << std::dec;
				}
				*(this->capture_log_) << '\n';

				this->log_line("info", "connection #" + std::to_string(client.id) + ": candidate frame type " +
				                       std::to_string(static_cast<unsigned>(frame.type)) + ", " +
				                       std::to_string(frame.declared_size) + " payload byte(s), " +
				                       (frame.encrypted ? "encrypted" : "plain") +
				                       " (reference framing, unverified)");
			}
			client.frames = decoded.frames.size();
			if (!decoded.note.empty()) *(this->capture_log_) << "[decode] " << decoded.note << '\n';
			this->capture_log_->flush();
		}

		for (auto& summary : this->summaries_)
		{
			if (summary.id == client.id)
			{
				summary.bytes = client.bytes;
				summary.frames = client.frames;
			}
		}
	}

	void StubServer::send_reply(Client& client)
	{
		if (client.reply_index >= this->replies_.size()) return;

		const auto& payload = this->replies_[client.reply_index];
		const auto sent = ::send(client.fd, payload.data(), static_cast<int>(payload.size()), 0);
		if (sent <= 0) return;

		this->log_line("info", "connection #" + std::to_string(client.id) + ": sent " +
		                       std::to_string(sent) + " canned byte(s) (reply " +
		                       std::to_string(client.reply_index + 1) + "/" +
		                       std::to_string(this->replies_.size()) + ")");
		++client.reply_index;
	}

	void StubServer::read_client(Client& client)
	{
		char buffer[8192];
		for (;;)
		{
			const auto received = ::recv(client.fd, buffer, sizeof(buffer), 0);
			if (received > 0)
			{
				this->record(client, buffer, static_cast<std::size_t>(received));
				if (this->config_.reply_on == "data") this->send_reply(client);
				continue;
			}
			if (received == 0)
			{
				this->close_client(client);
				return;
			}
#ifdef _WIN32
			if (WSAGetLastError() == WSAEWOULDBLOCK) return;
#else
			if (errno == EAGAIN || errno == EWOULDBLOCK) return;
#endif
			this->close_client(client);
			return;
		}
	}

	void StubServer::close_client(Client& client)
	{
		if (client.closed) return;
		client.closed = true;
		if (client.fd != invalid_socket) dwstub::close_socket(client.fd);
		client.fd = -1;
		if (client.raw) client.raw.close();

		this->log_line("info", "connection #" + std::to_string(client.id) + " closed: " +
		                       std::to_string(client.bytes) + " byte(s), " +
		                       std::to_string(client.frames) + " candidate frame(s)");
	}

	void StubServer::poll(const int timeout_ms)
	{
		fd_set read_fds;
		FD_ZERO(&read_fds);

		socket_t max_fd = this->listen_socket_;
		FD_SET(this->listen_socket_, &read_fds);
		for (const auto& client : this->clients_)
		{
			if (client->closed) continue;
			FD_SET(client->fd, &read_fds);
			max_fd = (std::max)(max_fd, client->fd);
		}

		timeval timeout{};
		timeout.tv_sec = timeout_ms / 1000;
		timeout.tv_usec = (timeout_ms % 1000) * 1000;

		const auto ready = ::select(max_fd + 1, &read_fds, nullptr, nullptr, &timeout);
		if (ready > 0)
		{
			if (FD_ISSET(this->listen_socket_, &read_fds)) this->accept_clients();
			for (const auto& client : this->clients_)
			{
				if (!client->closed && FD_ISSET(client->fd, &read_fds)) this->read_client(*client);
			}
		}

		this->clients_.erase(
			std::remove_if(this->clients_.begin(), this->clients_.end(),
			               [](const std::unique_ptr<Client>& client) { return client->closed; }),
			this->clients_.end());
	}

	void StubServer::run()
	{
		while (!this->stop_)
		{
			this->poll(50);
		}
	}

	void StubServer::stop()
	{
		this->stop_ = true;
	}
}
