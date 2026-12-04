#include "dwstub/inspect.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace dwstub
{
	namespace
	{
		std::uint32_t read_le32(const unsigned char* data)
		{
			return static_cast<std::uint32_t>(data[0]) |
			       (static_cast<std::uint32_t>(data[1]) << 8) |
			       (static_cast<std::uint32_t>(data[2]) << 16) |
			       (static_cast<std::uint32_t>(data[3]) << 24);
		}

		std::string at(const std::size_t offset, const std::string& text)
		{
			return "offset " + std::to_string(offset) + ": " + text;
		}
	}

	DecodeResult decode_stream(const std::string& data, const std::uint32_t max_frame_bytes)
	{
		DecodeResult result{};
		const auto* bytes = reinterpret_cast<const unsigned char*>(data.data());

		while (result.consumed + 4 <= data.size())
		{
			const auto offset = result.consumed;
			const auto declared = read_le32(bytes + offset);

			if (declared == 0 || declared > max_frame_bytes)
			{
				result.note = at(offset, "length field " + std::to_string(declared) +
				                         " outside 1.." + std::to_string(max_frame_bytes) +
				                         "; reference framing does not fit, remainder left unparsed");
				break;
			}

			if (offset + 5 > data.size())
			{
				result.note = at(offset, "incomplete header (need 5 bytes, have " +
				                         std::to_string(data.size() - offset) + ")");
				break;
			}

			Frame frame{};
			frame.declared_size = declared;
			frame.encrypted = bytes[offset + 4] != 0;
			frame.header_bytes = 5 + (frame.encrypted ? 4 : 0);
			frame.total_bytes = frame.header_bytes + declared;
			const auto total = frame.total_bytes;

			if (offset + total > data.size())
			{
				result.note = at(offset, "incomplete frame: declared " + std::to_string(total) +
				                         " byte(s), have " + std::to_string(data.size() - offset));
				break;
			}

			if (frame.encrypted)
			{
				frame.seed = read_le32(bytes + offset + 5);
				if (declared < 5)
				{
					frame.encrypted = false;
					result.note = at(offset, "declared payload " + std::to_string(declared) +
					                         " byte(s) too short for checksum+type");
					result.consumed += total;
					break;
				}
			}

			const auto payload_offset = offset + frame.header_bytes;
			frame.payload.assign(data, payload_offset, declared);

			const auto* body = reinterpret_cast<const unsigned char*>(frame.payload.data());
			if (frame.encrypted)
			{
				frame.checksum = read_le32(body);
				frame.type = body[4];
			}
			else
			{
				if (declared < 1)
				{
					result.note = at(offset, "empty payload, no type byte");
					result.consumed += total;
					break;
				}
				frame.type = body[0];
			}

			result.frames.push_back(std::move(frame));
			result.consumed += total;
		}

		if (result.note.empty())
		{
			if (result.consumed < data.size())
			{
				result.note = at(result.consumed, std::to_string(data.size() - result.consumed) +
				                                  " trailing byte(s), need at least 4 for a length field");
			}
		}

		return result;
	}

	std::string hex_dump(const std::string& data, const std::size_t base_offset)
	{
		std::string out;
		char buffer[16];
		for (std::size_t i = 0; i < data.size(); i += 16)
		{
			const auto count = std::min<std::size_t>(16, data.size() - i);
			std::snprintf(buffer, sizeof(buffer), "%08zx  ", base_offset + i);
			out += buffer;
			for (std::size_t j = 0; j < 16; ++j)
			{
				if (j < count)
				{
					std::snprintf(buffer, sizeof(buffer), "%02x ",
					              static_cast<unsigned char>(data[i + j]));
					out += buffer;
				}
				else
				{
					out += "   ";
				}
			}
			out += " |";
			for (std::size_t j = 0; j < count; ++j)
			{
				const auto c = static_cast<unsigned char>(data[i + j]);
				out += (c >= 0x20 && c < 0x7f) ? static_cast<char>(c) : '.';
			}
			out += "|\n";
		}
		return out;
	}

	std::string printable_strings(const std::string& data, const std::size_t min_length)
	{
		std::string out;
		std::string run;
		for (const char ch : data)
		{
			const auto c = static_cast<unsigned char>(ch);
			if (c >= 0x20 && c < 0x7f)
			{
				run.push_back(ch);
				continue;
			}
			if (run.size() >= min_length)
			{
				out += run;
				out.push_back('\n');
			}
			run.clear();
		}
		if (run.size() >= min_length)
		{
			out += run;
			out.push_back('\n');
		}
		return out;
	}
}
