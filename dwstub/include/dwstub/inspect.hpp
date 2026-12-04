#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace dwstub
{
	// One candidate frame under the open-iw5 reference framing. Every field here is
	// inferred from that reference implementation, not confirmed against iw5-mod.exe.
	struct Frame
	{
		std::uint32_t declared_size{0};
		std::uint32_t seed{0};
		std::uint32_t checksum{0};
		std::uint8_t type{0};
		bool encrypted{false};
		std::size_t total_bytes{0};
		std::size_t header_bytes{0};
		std::string payload;
	};

	struct DecodeResult
	{
		std::vector<Frame> frames;
		std::size_t consumed{0};
		// Empty when the buffer ended on a frame boundary.
		std::string note;
	};

	DecodeResult decode_stream(const std::string& data, std::uint32_t max_frame_bytes = 1u << 20);

	std::string hex_dump(const std::string& data, std::size_t base_offset = 0);

	// Printable runs of at least `min_length` characters, for eyeballing auth payloads.
	std::string printable_strings(const std::string& data, std::size_t min_length = 4);
}
