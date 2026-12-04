#pragma once

#include <string>

#include "iw5c/config.hpp"

namespace iw5c
{
	// Deterministic, commented `config_mp.cfg` fragment. Only emits dvars the operator configured.
	[[nodiscard]] std::string render_config_cfg(const Config& config);

	// Hosts-file block redirecting the configured service names. Empty in `official` mode.
	[[nodiscard]] std::string render_hosts_block(const Config& config);
}
