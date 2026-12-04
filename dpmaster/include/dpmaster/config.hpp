#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace dpmaster
{
	struct Limits
	{
		// 0 disables the limit.
		std::size_t max_servers_per_ip{25};
		std::size_t max_servers_per_game{10};

		std::uint32_t ping_interval_ms{100};
		std::uint32_t ping_burst{20};
		std::uint32_t pending_timeout_sec{120};
		std::uint32_t registered_timeout_sec{900};
		int t7_min_protocol{7};

		std::vector<std::string> bad_name_substrings{"http", "discord.gg"};
	};

	struct Config
	{
		std::string bind_address{"0.0.0.0"};
		std::uint16_t port{20810};

		std::string log_level{"info"};
		std::string stats_file{};
		std::uint32_t stats_interval_sec{300};
		// Newline separated bot names served for `getbots`. Empty keeps the built-in list.
		std::string bot_names_file{};

		Limits limits{};

		// Loads an INI file. An absent file is an error; a malformed value is an error.
		static bool load(const std::string& path, Config& out, std::string* error);
		// Parses INI text (used by tests).
		static bool parse(const std::string& text, Config& out, std::string* error);

		[[nodiscard]] std::string describe() const;
	};
}
