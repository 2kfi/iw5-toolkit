#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace iw5c
{
	enum class BackendMode
	{
		official, // leave the shipped endpoints untouched
		custom,   // apply locally hosted endpoints
	};

	struct EndpointOverride
	{
		std::string hostname; // original service name, e.g. mw3-pc-auth.prod.demonware.net
		std::string address;  // IPv4 literal of the local service
	};

	struct DvarValue
	{
		std::string name;
		std::string value;
	};

	struct Config
	{
		std::string game{"IW5"};
		int protocol{1};

		std::string master_host{"127.0.0.1"};
		std::uint16_t master_port{20810};

		BackendMode backend{BackendMode::custom};
		std::vector<EndpointOverride> demonware_overrides{};
		std::vector<DvarValue> dvars{};

		// Loads and validates an INI file. Any error rejects the whole file.
		static bool load(const std::string& path, Config& out, std::string* error);
		static bool parse(const std::string& text, Config& out, std::string* error);

		// Validates an already populated config (hostnames, ports, addresses, dvar names).
		bool validate(std::string* error) const;

		[[nodiscard]] std::string describe() const;
	};
}
