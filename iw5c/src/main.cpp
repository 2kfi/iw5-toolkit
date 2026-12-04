#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#endif

#include "iw5c/config.hpp"
#include "iw5c/protocol.hpp"
#include "iw5c/render.hpp"

namespace
{
	void print_usage()
	{
		std::cout <<
			"iw5c - IW5 client configuration and endpoint tool\n"
			"\n"
			"Usage: iw5c <command> [options]\n"
			"\n"
			"Commands:\n"
			"  check    Validate the configuration and print the effective settings\n"
			"  render   Emit config_mp.cfg dvars and a hosts-file block\n"
			"  probe    Query the configured master server with getservers\n"
			"\n"
			"Options:\n"
			"  --config <path>   INI file (default: ./iw5-client.ini)\n"
			"  --cfg <path>      render: write the config_mp.cfg fragment (use - for stdout)\n"
			"  --hosts <path>    render: write the hosts block (use - for stdout)\n"
			"  --timeout <ms>    probe: receive timeout (default: 2000)\n";
	}

	bool write_text(const std::string& path, const std::string& content)
	{
		if (path == "-")
		{
			std::cout << content;
			return static_cast<bool>(std::cout);
		}

		std::ofstream file{path, std::ios::binary | std::ios::trunc};
		if (!file) return false;
		file << content;
		return static_cast<bool>(file);
	}

	int run_probe(const iw5c::Config& config, const int timeout_ms)
	{
		const auto result = iw5c::probe_master(config, timeout_ms);

		if (!result.responded)
		{
			std::cerr << "error: " << result.error << '\n';
			return 3;
		}

		std::cout << "master " << config.master_host << ':' << config.master_port
		          << " returned " << result.servers.size() << " server(s)"
		          << (result.saw_eot ? " (EOT)" : " (incomplete: no EOT)") << '\n';

		for (const auto& server : result.servers)
		{
			char address[INET_ADDRSTRLEN]{};
			const auto host = htonl(server.ip);
			inet_ntop(AF_INET, &host, address, sizeof(address));
			std::cout << "  " << address << ':' << server.port << '\n';
		}

		if (!result.error.empty())
		{
			std::cerr << "warning: " << result.error << '\n';
			return 4;
		}

		return result.saw_eot ? 0 : 4;
	}
}

int main(const int argc, char** argv)
{
	if (argc < 2)
	{
		print_usage();
		return 2;
	}

	const std::string command = argv[1];
	if (command == "--help" || command == "-h" || command == "help")
	{
		print_usage();
		return 0;
	}

	std::string config_path = "iw5-client.ini";
	std::string cfg_out;
	std::string hosts_out;
	int timeout_ms = 2000;

	for (int i = 2; i < argc; ++i)
	{
		const std::string arg = argv[i];
		if (arg == "--config" && i + 1 < argc) config_path = argv[++i];
		else if (arg == "--cfg" && i + 1 < argc) cfg_out = argv[++i];
		else if (arg == "--hosts" && i + 1 < argc) hosts_out = argv[++i];
		else if (arg == "--timeout" && i + 1 < argc)
		{
			char* end = nullptr;
			timeout_ms = static_cast<int>(std::strtol(argv[++i], &end, 10));
			if (!end || *end != '\0' || timeout_ms <= 0)
			{
				std::cerr << "error: --timeout must be a positive number of milliseconds\n";
				return 2;
			}
		}
		else
		{
			std::cerr << "error: unknown argument '" << arg << "'\n";
			return 2;
		}
	}

	iw5c::Config config{};
	std::string error;
	if (!iw5c::Config::load(config_path, config, &error))
	{
		std::cerr << "error: " << error << '\n';
		return 2;
	}

	if (command == "check")
	{
		std::cout << "config: " << config_path << "\n" << config.describe() << '\n';
		std::cout << "render policy: "
		          << (config.backend == iw5c::BackendMode::custom
		                  ? "custom backend, overrides enabled"
		                  : "official backend, overrides ignored")
		          << '\n';
		return 0;
	}

	if (command == "render")
	{
		if (cfg_out.empty() && hosts_out.empty())
		{
			std::cerr << "error: render needs --cfg <path|-> and/or --hosts <path|->\n";
			return 2;
		}

		if (!cfg_out.empty() && !write_text(cfg_out, iw5c::render_config_cfg(config)))
		{
			std::cerr << "error: cannot write '" << cfg_out << "'\n";
			return 1;
		}

		if (!hosts_out.empty())
		{
			const auto block = iw5c::render_hosts_block(config);
			if (block.empty())
			{
				std::cerr << "note: backend is official or has no overrides; hosts block is empty\n";
			}
			if (!write_text(hosts_out, block))
			{
				std::cerr << "error: cannot write '" << hosts_out << "'\n";
				return 1;
			}
		}

		return 0;
	}

	if (command == "probe")
	{
		return run_probe(config, timeout_ms);
	}

	std::cerr << "error: unknown command '" << command << "'\n";
	print_usage();
	return 2;
}
