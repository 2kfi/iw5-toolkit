#pragma once

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "dwstub/config.hpp"
#include "dwstub/socket_compat.hpp"

namespace dwstub
{
	struct SessionSummary
	{
		unsigned id{0};
		std::string peer;
		std::size_t bytes{0};
		std::size_t frames{0};
	};

	// Accepts TCP connections, records every byte, and optionally replays canned replies.
	// It does not implement a Demonware handshake: no response is invented.
	class StubServer
	{
	public:
		StubServer(Config config, std::ostream& log);
		~StubServer();

		StubServer(const StubServer&) = delete;
		StubServer& operator=(const StubServer&) = delete;

		bool start(std::string* error);
		void poll(int timeout_ms);
		void run();
		void stop();

		[[nodiscard]] std::uint16_t port() const { return this->bound_port_; }
		[[nodiscard]] const std::vector<SessionSummary>& sessions() const { return this->summaries_; }
		// Raw bytes of the most recently accepted connection (for tests and tooling).
		[[nodiscard]] const std::string& last_bytes() const { return this->last_bytes_; }

	private:
		struct Client;

		void log_line(const char* level, const std::string& message);
		void accept_clients();
		void read_client(Client& client);
		void close_client(Client& client);
		void send_reply(Client& client);
		void record(Client& client, const char* data, std::size_t length);
		bool load_replies(std::string* error);

		Config config_;
		std::ostream& log_;
		socket_t listen_socket_{invalid_socket};
		std::uint16_t bound_port_{0};
		bool stop_{false};
		std::ofstream* capture_log_{nullptr};
		std::vector<std::unique_ptr<Client>> clients_;
		std::vector<SessionSummary> summaries_;
		std::vector<std::string> replies_;
		std::string last_bytes_;
		unsigned next_id_{0};
	};
}
