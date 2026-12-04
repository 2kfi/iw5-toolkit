#include <string>

#include "dwstub/config.hpp"
#include "test_util.hpp"

int main()
{
	dwstub::Config config{};
	std::string error;

	CHECK(dwstub::Config::parse("[stub]\nport = 3074\noutput_dir = cap\nlog_level = debug\n", config, &error));
	CHECK_EQ(config.port, 3074);
	CHECK_EQ(config.output_dir, std::string{"cap"});
	CHECK_EQ(config.log_level, std::string{"debug"});
	CHECK_EQ(config.max_frame_bytes, 1048576u);
	CHECK_EQ(config.reply_on, std::string{"never"});

	CHECK(!dwstub::Config::parse("[stub]\nport = 0\n", config, &error));
	CHECK(!dwstub::Config::parse("[stub]\nport = 70000\n", config, &error));
	CHECK(!dwstub::Config::parse("[stub]\nmax_frame_bytes = 0\n", config, &error));
	CHECK(!dwstub::Config::parse("[stub]\nreply_on = sometimes\n", config, &error));
	CHECK(!dwstub::Config::parse("[stub]\nreply_on = data\n", config, &error));
	CHECK(!dwstub::Config::parse("[stub]\nnope = 1\n", config, &error));
	CHECK(!dwstub::Config::parse("[stub]\nport 3074\n", config, &error));

	CHECK(dwstub::Config::parse(
		"[stub]\nreply_on = connect\nreply_hex_file = replies.hex\n", config, &error));
	CHECK_EQ(config.reply_on, std::string{"connect"});

	std::string bytes;
	CHECK(dwstub::parse_hex("de ad be ef", bytes));
	CHECK_EQ(bytes.size(), 4u);
	CHECK_EQ(bytes, std::string("\xde\xad\xbe\xef", 4));

	CHECK(dwstub::parse_hex("DEADBEEF", bytes));
	CHECK_EQ(bytes.size(), 4u);

	CHECK(dwstub::parse_hex("de:ad-be ef", bytes));
	CHECK_EQ(bytes.size(), 4u);

	CHECK(!dwstub::parse_hex("abc", bytes));
	CHECK(!dwstub::parse_hex("zz", bytes));

	dwstub::Config described{};
	described.port = 1234;
	described.output_dir = "captures";
	const auto text = described.describe();
	CHECK(text.find("1234") != std::string::npos);
	CHECK(text.find("captures") != std::string::npos);

	return test::finish("test_config");
}
