#include "iw5c/render.hpp"
#include "test_util.hpp"

#include <string>

using namespace iw5c;

int main()
{
	Config config{};
	config.game = "IW5";
	config.backend = BackendMode::custom;
	config.demonware_overrides = {
		{"mw3-pc-auth.prod.demonware.net", "127.0.0.1"},
		{"stun.us.demonware.net", "10.0.0.5"},
	};
	config.dvars = {
		{"net_masterServerPort", "20810"},
		{"r_drawSun", "0"},
	};

	const auto cfg = render_config_cfg(config);
	CHECK(cfg.find("seta net_masterServerPort \"20810\"\n") != std::string::npos);
	CHECK(cfg.find("seta r_drawSun \"0\"\n") != std::string::npos);
	CHECK(cfg.find("Game: IW5") != std::string::npos);
	CHECK(cfg.find("backend: custom") != std::string::npos);

	const auto hosts = render_hosts_block(config);
	CHECK(hosts.find("# BEGIN iw5-client\n") == 0);
	CHECK(hosts.find("127.0.0.1 mw3-pc-auth.prod.demonware.net\n") != std::string::npos);
	CHECK(hosts.find("10.0.0.5 stun.us.demonware.net\n") != std::string::npos);
	CHECK(hosts.size() >= 3 && hosts.substr(hosts.size() - 20).find("# END iw5-client") != std::string::npos);

	// Official mode never rewrites the shipped endpoints.
	Config official = config;
	official.backend = BackendMode::official;
	CHECK(render_hosts_block(official).empty());
	CHECK(render_config_cfg(official).find("seta net_masterServerPort") != std::string::npos);

	// No dvars -> explicit note, still deterministic.
	Config bare{};
	bare.backend = BackendMode::official;
	CHECK(render_config_cfg(bare).find("No dvars configured.") != std::string::npos);
	CHECK(render_hosts_block(bare).empty());

	return test::finish("test_render");
}
