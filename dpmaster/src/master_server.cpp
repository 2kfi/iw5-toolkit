#include "dpmaster/master_server.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <thread>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using socket_length_t = int;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>
using socket_length_t = socklen_t;
#endif

namespace dpmaster
{
	namespace
	{
		constexpr const char* DEFAULT_BOT_NAMES =
			"Alpha\nBravo\nCharlie\nDelta\nEcho\nFoxtrot\nGolf\nHotel\n"
			"India\nJuliett\nKilo\nLima\nMike\nNovember\nOscar\nPapa\n";

		int level_rank(const std::string& level)
		{
			if (level == "error") return 0;
			if (level == "warn") return 1;
			if (level == "info") return 2;
			if (level == "debug") return 3;
			return 2;
		}
	}

	MasterServer::MasterServer(Config config, std::ostream& log)
		: config_(std::move(config)), log_(log), registry_(config_.limits)
	{
	}

	void MasterServer::log_line(const char* level, const std::string& message) const
	{
		if (level_rank(level) > level_rank(config_.log_level)) return;
		this->log_ << "[" << level << "] " << message << '\n';
	}

	bool MasterServer::start(std::string* error)
	{
#ifdef _WIN32
		WSADATA data{};
		if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
		{
			if (error) *error = "WSAStartup failed";
			return false;
		}
#endif

		Address bind_address{};
		if (!Address::parse(this->config_.bind_address, this->config_.port, bind_address, error))
		{
			return false;
		}

		this->socket_ = static_cast<int>(::socket(AF_INET, SOCK_DGRAM, 0));
		if (this->socket_ < 0)
		{
			if (error) *error = "cannot create UDP socket";
			return false;
		}

		int reuse = 1;
		::setsockopt(this->socket_, SOL_SOCKET, SO_REUSEADDR,
#ifdef _WIN32
		             reinterpret_cast<const char*>(&reuse),
#else
		             &reuse,
#endif
		             sizeof(reuse));

		if (::bind(this->socket_, reinterpret_cast<const sockaddr*>(&bind_address.addr),
		           sizeof(bind_address.addr)) != 0)
		{
			if (error) *error = "cannot bind " + bind_address.to_string() + ": " + std::strerror(errno);
			return false;
		}

		sockaddr_in actual{};
		socket_length_t length = sizeof(actual);
		::getsockname(this->socket_, reinterpret_cast<sockaddr*>(&actual), &length);
		this->bound_port_ = ntohs(actual.sin_port);

#ifndef _WIN32
		const auto flags = ::fcntl(this->socket_, F_GETFL, 0);
		::fcntl(this->socket_, F_SETFL, flags | O_NONBLOCK);
#else
		u_long mode = 1;
		::ioctlsocket(this->socket_, FIONBIO, &mode);
#endif

		this->started_ = Clock::now();
		this->last_ping_ = this->started_;
		this->last_prune_ = this->started_;
		this->last_stats_ = this->started_;

		this->log_line("info", "listening on " + bind_address.to_string(false) + ":" +
		                       std::to_string(this->bound_port_));
		return true;
	}

	void MasterServer::stop()
	{
		this->stop_ = true;
	}

	void MasterServer::run()
	{
		std::vector<char> buffer(65536);

		while (!this->stop_)
		{
			sockaddr_in source{};
			socket_length_t length = sizeof(source);
			const auto received = ::recvfrom(this->socket_, buffer.data(),
			                                 static_cast<int>(buffer.size()), 0,
			                                 reinterpret_cast<sockaddr*>(&source), &length);

			if (received > 0)
			{
				Address address{source};
				this->handle_datagram(address, std::string(buffer.data(), received));
			}
			else
			{
				std::this_thread::sleep_for(std::chrono::milliseconds(5));
			}

			const auto now = Clock::now();
			this->tick(now);
		}
	}

	void MasterServer::tick(const Clock::time_point now)
	{
		if (now - this->last_ping_ >= std::chrono::milliseconds(this->config_.limits.ping_interval_ms))
		{
			this->last_ping_ = now;
			std::vector<std::pair<Address, std::string>> pings;
			this->registry_.schedule_pings(now, this->config_.limits.ping_burst, pings);
			for (const auto& ping : pings)
			{
				this->send_datagram(ping.first, build_packet("getinfo", ping.second));
			}
		}

		if (now - this->last_prune_ >= std::chrono::seconds(1))
		{
			this->last_prune_ = now;
			this->registry_.prune(now);
		}

		if (!this->config_.stats_file.empty() &&
		    now - this->last_stats_ >= std::chrono::seconds(this->config_.stats_interval_sec))
		{
			this->last_stats_ = now;
			this->write_stats();
		}
	}

	void MasterServer::send_datagram(const Address& target, const std::string& data)
	{
		::sendto(this->socket_, data.data(), static_cast<int>(data.size()), 0,
		         reinterpret_cast<const sockaddr*>(&target.addr), sizeof(target.addr));
	}

	void MasterServer::handle_datagram(const Address& source, const std::string& data)
	{
		if (!is_dp_packet(data))
		{
			this->log_line("warn", "ignored non-DP datagram from " + source.to_string());
			return;
		}

		const auto request = parse_request(data);

		if (request.command == "getservers")
		{
			this->handle_getservers(source, request.data);
		}
		else if (request.command == "heartbeat")
		{
			if (!this->registry_.heartbeat(source))
			{
				this->log_line("warn", "heartbeat from " + source.to_string() +
				                       " rejected: max_servers_per_ip reached");
			}
			else
			{
				this->log_line("debug", "heartbeat from " + source.to_string());
			}
		}
		else if (request.command == "infoResponse")
		{
			std::string error;
			if (!this->registry_.apply_info_response(source, request.data, &error))
			{
				this->log_line("warn", "infoResponse from " + source.to_string() + " rejected: " + error);
			}
			else
			{
				GameServer server{};
				this->registry_.find(source, server);
				this->log_line("info", std::string{"registered "} + game_name(server.game) + " (" +
				                       std::to_string(server.protocol) + "): " + source.to_string() +
				                       " - " + server.name);
			}
		}
		else if (request.command == "getbots")
		{
			this->handle_getbots(source);
		}
		else
		{
			this->log_line("warn", "unhandled command '" + request.command + "' from " +
			                       source.to_string());
		}
	}

	void MasterServer::handle_getservers(const Address& source, const std::string& data)
	{
		const auto params = split_parameters(data);
		if (params.size() < 2)
		{
			this->log_line("warn", "getservers without <game> <protocol> from " + source.to_string());
			return;
		}

		const auto game = parse_game(params[0]);
		if (game == Game::unknown)
		{
			this->log_line("warn", "getservers with unknown game '" + params[0] + "' from " +
			                       source.to_string());
			return;
		}

		char* end = nullptr;
		const auto protocol = std::strtol(params[1].c_str(), &end, 10);
		if (!end || *end != '\0')
		{
			this->log_line("warn", "getservers with invalid protocol '" + params[1] + "'");
			return;
		}

		const auto servers = this->registry_.registered_servers(game, static_cast<int>(protocol));

		std::vector<ServerEndpoint> endpoints;
		endpoints.reserve(servers.size());
		for (const auto& entry : servers)
		{
			endpoints.push_back({entry.first.ip(), entry.first.port()});
		}

		std::size_t packets = 0;
		for (const auto& payload : encode_getservers_response(endpoints))
		{
			this->send_datagram(source, build_packet("getserversResponse", payload));
			++packets;
		}

		this->log_line("info", std::string{"getservers "} + game_name(game) + " protocol " +
		                       std::to_string(protocol) + " -> " + std::to_string(endpoints.size()) +
		                       " server(s) in " + std::to_string(packets) + " packet(s) for " +
		                       source.to_string());
	}

	void MasterServer::handle_getbots(const Address& source)
	{
		this->send_datagram(source, build_packet("getbotsResponse", this->load_bot_names()));
		this->log_line("info", "sent bot names to " + source.to_string());
	}

	std::string MasterServer::load_bot_names() const
	{
		const auto& path = this->config_.bot_names_file;
		if (path.empty()) return DEFAULT_BOT_NAMES;

		std::ifstream file{path};
		if (!file)
		{
			this->log_line("warn", "cannot read bot_names_file '" + path + "', using defaults");
			return DEFAULT_BOT_NAMES;
		}

		std::stringstream buffer;
		buffer << file.rdbuf();
		auto text = buffer.str();
		if (text.find('\n') == std::string::npos && text.find('\r') == std::string::npos)
		{
			text.push_back('\n');
		}
		return text;
	}

	void MasterServer::write_stats()
	{
		std::ostringstream json;
		json << '{';
		bool first = true;
		for (const auto game : {Game::iw4, Game::iw5, Game::iw6, Game::iw7, Game::s1, Game::t7})
		{
			const auto count = this->registry_.registered_count(game);
			if (!first) json << ',';
			first = false;

			auto name = std::string{game_name(game)};
			std::transform(name.begin(), name.end(), name.begin(),
			               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			json << '"' << name << "\":{\"servers\":" << count << '}';
		}
		json << '}';

		std::ofstream file{this->config_.stats_file};
		if (!file)
		{
			this->log_line("warn", "cannot write stats file '" + this->config_.stats_file + "'");
			return;
		}
		file << json.str();
	}
}
