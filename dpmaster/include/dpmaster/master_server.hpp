#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

#include "dpmaster/config.hpp"
#include "dpmaster/registry.hpp"
#include "dpmaster/socket_compat.hpp"

namespace dpmaster
{
	class MasterServer
	{
	public:
		using Clock = std::chrono::steady_clock;

		MasterServer(Config config, std::ostream& log);

		// Binds the UDP socket. Reports a human readable reason on failure.
		bool start(std::string* error);
		void run();
		void stop();

		// Actual port, useful when configured with port 0 in tests.
		[[nodiscard]] std::uint16_t bound_port() const { return bound_port_; }

		// Handles a single datagram. Exposed for tests.
		void handle_datagram(const Address& source, const std::string& data);

		// Runs scheduling / expiry / statistics once. Exposed for tests.
		void tick(Clock::time_point now);

		[[nodiscard]] Registry& registry() { return registry_; }

	private:
		Config config_;
		std::ostream& log_;
		Registry registry_;
		socket_t socket_{invalid_socket};
		std::uint16_t bound_port_{};
		std::atomic<bool> stop_{false};

		Clock::time_point last_ping_{};
		Clock::time_point last_prune_{};
		Clock::time_point last_stats_{};
		Clock::time_point started_{};

		void log_line(const char* level, const std::string& message) const;
		void send_datagram(const Address& target, const std::string& data);
		void handle_getservers(const Address& source, const std::string& data);
		void handle_getbots(const Address& source);
		void write_stats();
		[[nodiscard]] std::string load_bot_names() const;
	};
}
