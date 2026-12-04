#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace dpmaster
{
	// DP Master Server (id Tech) command packet: 0xFF 0xFF 0xFF 0xFF <command>[ <data>].
	inline constexpr std::string_view DP_CONNECTIONLESS_PREFIX{"\xFF\xFF\xFF\xFF", 4};
	inline constexpr std::size_t DP_ENTRY_SIZE = 6; // 4 byte IPv4 + 2 byte port, network order
	inline constexpr std::size_t DP_MTU = 1400;     // response payload budget per datagram

	struct Request
	{
		std::string command;
		std::string data;
	};

	[[nodiscard]] bool is_dp_packet(std::string_view packet);
	[[nodiscard]] Request parse_request(std::string_view packet);
	[[nodiscard]] std::string build_packet(std::string_view command, std::string_view data);

	// Whitespace separated parameters, as used by getservers <game> <protocol>.
	[[nodiscard]] std::vector<std::string> split_parameters(std::string_view data);

	struct ServerEndpoint
	{
		std::uint32_t ip{};   // host byte order
		std::uint16_t port{}; // host byte order
	};

	// One or more `getserversResponse` payloads. Every entry is prefixed with '\',
	// the last payload ends with "\EOT\0\0\0" (id Tech convention).
	[[nodiscard]] std::vector<std::string> encode_getservers_response(
		const std::vector<ServerEndpoint>& servers, std::size_t mtu = DP_MTU);

	// Holds a Quake-style info string: "\key\value\key\value".
	class InfoString
	{
	public:
		InfoString() = default;
		explicit InfoString(std::string_view text);

		[[nodiscard]] std::string get(const std::string& key) const;
		void set(const std::string& key, const std::string& value);
		[[nodiscard]] const std::unordered_map<std::string, std::string>& entries() const;

	private:
		std::unordered_map<std::string, std::string> entries_{};
	};
}
