#include <csignal>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#include "dpmaster/config.hpp"
#include "dpmaster/master_server.hpp"

namespace
{
	dpmaster::MasterServer* active_server = nullptr;

	void handle_signal(int)
	{
		if (active_server) active_server->stop();
	}

	void print_usage()
	{
		std::cout <<
			"dpmaster - DP (id Tech) master server for a privately hosted IW5 environment\n"
			"\n"
			"Usage: dpmaster [options]\n"
			"  --config <path>   INI configuration file (default: ./dpmaster.ini if present)\n"
			"  --port <port>     Override the UDP port from the configuration\n"
			"  --print-config    Print the effective configuration and exit\n"
			"  --version         Print the version and exit\n"
			"  --help            Print this help and exit\n";
	}
}

int main(const int argc, char** argv)
{
	dpmaster::Config config{};
	std::string config_path;
	bool print_config = false;
	std::uint16_t port_override = 0;

	for (int i = 1; i < argc; ++i)
	{
		const std::string arg = argv[i];
		if (arg == "--help" || arg == "-h")
		{
			print_usage();
			return 0;
		}
		if (arg == "--version")
		{
			std::cout << "dpmaster 1.0.0\n";
			return 0;
		}
		if (arg == "--print-config")
		{
			print_config = true;
			continue;
		}
		if (arg == "--config" && i + 1 < argc)
		{
			config_path = argv[++i];
			continue;
		}
		if (arg == "--port" && i + 1 < argc)
		{
			char* end = nullptr;
			const auto value = std::strtol(argv[++i], &end, 10);
			if (!end || *end != '\0' || value <= 0 || value > 65535)
			{
				std::cerr << "error: --port requires 1..65535\n";
				return 2;
			}
			port_override = static_cast<std::uint16_t>(value);
			continue;
		}

		std::cerr << "error: unknown argument '" << arg << "'\n";
		print_usage();
		return 2;
	}

	if (!config_path.empty())
	{
		std::string error;
		if (!dpmaster::Config::load(config_path, config, &error))
		{
			std::cerr << "error: " << error << '\n';
			return 2;
		}
	}
	else
	{
		std::string error;
		if (dpmaster::Config::load("dpmaster.ini", config, &error))
		{
			std::cout << "[info] loaded dpmaster.ini\n";
		}
	}

	if (port_override != 0)
	{
		config.port = port_override;
	}

	if (print_config)
	{
		std::cout << config.describe() << '\n';
		return 0;
	}

	dpmaster::MasterServer server{config, std::cout};
	active_server = &server;

	std::string error;
	if (!server.start(&error))
	{
		std::cerr << "error: " << error << '\n';
		return 1;
	}

	std::signal(SIGINT, handle_signal);
	std::signal(SIGTERM, handle_signal);

	std::cout << "[info] ready - press Ctrl+C to stop\n";
	server.run();

	std::cout << "[info] shutting down\n";
	active_server = nullptr;
	return 0;
}
