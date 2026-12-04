#include <string>

#include "dwstub/inspect.hpp"
#include "test_util.hpp"

namespace
{
	std::string le32(const std::uint32_t value)
	{
		std::string out(4, '\0');
		out[0] = static_cast<char>(value & 0xff);
		out[1] = static_cast<char>((value >> 8) & 0xff);
		out[2] = static_cast<char>((value >> 16) & 0xff);
		out[3] = static_cast<char>((value >> 24) & 0xff);
		return out;
	}
}

int main()
{
	using namespace dwstub;

	// Plain frame: 4-byte length + encrypted flag + [type][payload].
	const std::string plain = le32(5) + std::string(1, '\0') + std::string("\x07" "abcd", 5);
	const auto decoded = decode_stream(plain);
	CHECK_EQ(decoded.frames.size(), 1u);
	CHECK_EQ(decoded.frames[0].declared_size, 5u);
	CHECK(!decoded.frames[0].encrypted);
	CHECK_EQ(static_cast<int>(decoded.frames[0].type), 7);
	CHECK_EQ(decoded.frames[0].payload.size(), 5u);
	CHECK_EQ(decoded.consumed, plain.size());
	CHECK(decoded.note.empty());

	// Encrypted frame: length + flag + seed + [checksum][type][payload].
	const std::string encrypted = le32(8) + std::string(1, '\1') + le32(0x11223344) +
	                              le32(0xDEADBEEF) + std::string("\x02" "xyz", 4);
	const auto decoded_enc = decode_stream(encrypted);
	CHECK_EQ(decoded_enc.frames.size(), 1u);
	CHECK(decoded_enc.frames[0].encrypted);
	CHECK_EQ(decoded_enc.frames[0].seed, 0x11223344u);
	CHECK_EQ(decoded_enc.frames[0].checksum, 0xDEADBEEFu);
	CHECK_EQ(static_cast<int>(decoded_enc.frames[0].type), 2);
	CHECK_EQ(decoded_enc.frames[0].total_bytes, encrypted.size());

	// Two frames in one stream.
	const auto pair = decode_stream(plain + plain);
	CHECK_EQ(pair.frames.size(), 2u);
	CHECK_EQ(pair.consumed, 2 * plain.size());

	// Truncated frame is not invented.
	const auto partial = decode_stream(le32(20) + std::string(5, 'x'));
	CHECK(partial.frames.empty());
	CHECK(partial.note.find("incomplete frame") != std::string::npos);

	// Implausible length is reported, not swallowed.
	const auto implausible = decode_stream(le32(0) + "abcd");
	CHECK(implausible.frames.empty());
	CHECK(implausible.note.find("outside 1..") != std::string::npos);

	// Trailing bytes short of a length field are reported.
	const auto trailing = decode_stream(plain + "ab");
	CHECK_EQ(trailing.frames.size(), 1u);
	CHECK(trailing.note.find("trailing") != std::string::npos);

	// Hex dump: offset, bytes, ascii.
	const std::string dump = hex_dump(std::string("\x00\x41\xff", 3), 0x10);
	CHECK(dump.find("00000010") != std::string::npos);
	CHECK(dump.find("41") != std::string::npos);
	CHECK(dump.find(".A.") != std::string::npos);

	CHECK_EQ(printable_strings(std::string("hello\0world!!", 13), 4), std::string{"hello\nworld!!\n"});
	CHECK(printable_strings(std::string("ab\0cd", 5), 4).empty());

	return test::finish("test_inspect");
}
