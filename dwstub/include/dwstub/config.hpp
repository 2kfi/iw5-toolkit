#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace dwstub
{
	struct Config
	{
		std::string bind_address{"0.0.0.0"};
		// 3074 is an example only. The port this client actually uses is UNKNOWN.
		std::uint16_t port{3074};

		// Largest length field accepted while looking for frames.
		std::uint32_t max_frame_bytes{1u << 20};

		// Directory for the raw capture and the hexdump log.
		std::string output_dir{"dwstub-capture"};

		// Optional canned responses, one hex string per line.
		std::string reply_hex_file{};
		// never | connect | data
		std::string reply_on{"never"};

		std::string log_level{"info"};

		static bool load(const std::string& path, Config& out, std::string* error);
		static bool parse(const std::string& text, Config& out, std::string* error);

		[[nodiscard]] std::string describe() const;
	};

	// Decodes "ff 00 0a" / "ff000a" into bytes. Fails on odd digits or non-hex characters.
	bool parse_hex(const std::string& text, std::string& out);
}
