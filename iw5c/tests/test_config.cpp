#include "iw5c/config.hpp"
#include "test_util.hpp"

#include <string>

using namespace iw5c;

namespace
{
	const char* VALID = R"(
# local test backend
[client]
game = IW5
protocol = 1

[master]
host = 127.0.0.1
port = 20810

[backend]
mode = custom

[backend.demonware]
mw3-pc-auth.prod.demonware.net = 127.0.0.1
mw3-pc-lobby.prod.demonware.net = 127.0.0.1
stun.us.demonware.net = 127.0.0.1

[dvars]
net_masterServerPort = 20810
r_drawSun = 0
)";
}

int main()
{
	// Valid file
	{
		Config config{};
		std::string error;
		CHECK(Config::parse(VALID, config, &error));
		CHECK_EQ(error, std::string{});
		CHECK_EQ(config.game, std::string{"IW5"});
		CHECK_EQ(config.protocol, 1);
		CHECK_EQ(config.master_host, std::string{"127.0.0.1"});
		CHECK_EQ(config.master_port, 20810);
		CHECK(config.backend == BackendMode::custom);
		CHECK_EQ(config.demonware_overrides.size(), static_cast<std::size_t>(3));
		CHECK_EQ(config.dvars.size(), static_cast<std::size_t>(2));
		CHECK_EQ(config.demonware_overrides.at(0).hostname,
		         std::string{"mw3-pc-auth.prod.demonware.net"});
	}

	// Hostname master is accepted (resolved at probe time, not at validation time)
	{
		Config config{};
		std::string error;
		CHECK(Config::parse("[master]\nhost = master.example.test\n", config, &error));
		CHECK_EQ(config.master_host, std::string{"master.example.test"});
	}

	// Rejections
	{
		Config config{};
		std::string error;
		CHECK(!Config::parse("[client]\ngame = MW3\n", config, &error));
		CHECK(error.find("client.game") != std::string::npos);

		CHECK(!Config::parse("[master]\nport = 0\n", config, &error));
		CHECK(error.find("master.port") != std::string::npos);

		CHECK(!Config::parse("[master]\nport = 70000\n", config, &error));
		CHECK(error.find("master.port") != std::string::npos);

		CHECK(!Config::parse("[backend]\nmode = sideways\n", config, &error));
		CHECK(error.find("backend.mode") != std::string::npos);

		CHECK(!Config::parse("[unknown]\nkey = value\n", config, &error));
		CHECK(error.find("unknown key") != std::string::npos);

		CHECK(!Config::parse("[backend.demonware]\nbad host = 127.0.0.1\n", config, &error));
		CHECK(error.find("hostname") != std::string::npos);

		CHECK(!Config::parse("[backend.demonware]\nhost.test = not-an-ip\n", config, &error));
		CHECK(error.find("IPv4") != std::string::npos);

		CHECK(!Config::parse("[dvars]\nbad-name = 1\n", config, &error));
		CHECK(error.find("dvar name") != std::string::npos);

		CHECK(!Config::parse("[dvars]\nname = \"quoted\"\n", config, &error));
		CHECK(error.find("quote") != std::string::npos);

		CHECK(!Config::parse("garbage line\n", config, &error));
		CHECK(error.find("expected key = value") != std::string::npos);
	}

	// Defaults
	{
		Config config{};
		std::string error;
		CHECK(Config::parse("", config, &error));
		CHECK_EQ(config.master_port, 20810);
		CHECK_EQ(config.game, std::string{"IW5"});
		CHECK(config.backend == BackendMode::custom);
		CHECK(config.demonware_overrides.empty());
		CHECK(config.dvars.empty());
	}

	return test::finish("test_config");
}
