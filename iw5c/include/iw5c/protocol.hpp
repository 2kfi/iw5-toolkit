#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "iw5c/config.hpp"

namespace iw5c
{
	inline constexpr std::string_view DP_PREFIX{"\xFF\xFF\xFF\xFF", 4};

	struct ServerEndpoint
	{
		std::uint32_t ip{};   // host byte order
		std::uint16_t port{}; // host byte order
	};

	[[nodiscard]] std::string build_request(std::string_view command, std::string_view data);

	// Parses a `getserversResponse` payload. Returns false on a truncated entry.
	[[nodiscard]] bool decode_getservers_response(std::string_view payload,
	                                              std::vector<ServerEndpoint>& servers,
	                                              bool& saw_eot);

	struct ProbeResult
	{
		bool responded{false};
		bool saw_eot{false};
		std::vector<ServerEndpoint> servers{};
		std::string error{};
	};

	// Sends `getservers <game> <protocol>` to the configured master server and collects the reply.
	[[nodiscard]] ProbeResult probe_master(const Config& config, int timeout_ms);
}
