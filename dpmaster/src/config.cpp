#include "dpmaster/config.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace dpmaster
{
	namespace
	{
		std::string trim(const std::string& value)
		{
			const auto begin = value.find_first_not_of(" \t\r\n");
			if (begin == std::string::npos) return {};
			const auto end = value.find_last_not_of(" \t\r\n");
			return value.substr(begin, end - begin + 1);
		}

		std::string lower(std::string value)
		{
			std::transform(value.begin(), value.end(), value.begin(),
			               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return value;
		}

		bool parse_u32(const std::string& text, std::uint32_t& out)
		{
			if (text.empty()) return false;
			char* end = nullptr;
			const auto value = std::strtoul(text.c_str(), &end, 10);
			if (!end || *end != '\0') return false;
			out = static_cast<std::uint32_t>(value);
			return true;
		}

		bool parse_list(const std::string& text, std::vector<std::string>& out)
		{
			out.clear();
			std::stringstream stream{text};
			std::string item;
			while (std::getline(stream, item, ','))
			{
				item = lower(trim(item));
				if (!item.empty()) out.push_back(item);
			}
			return true;
		}

		bool set_value(Config& config, const std::string& section, const std::string& key,
		               const std::string& value, std::string& error)
		{
			const auto full = section + "." + key;

			if (full == "server.bind")
			{
				config.bind_address = value;
				return true;
			}
			if (full == "server.port")
			{
				std::uint32_t port = 0;
				if (!parse_u32(value, port) || port == 0 || port > 65535)
				{
					error = "server.port must be 1..65535";
					return false;
				}
				config.port = static_cast<std::uint16_t>(port);
				return true;
			}
			if (full == "server.log_level")
			{
				const auto level = lower(value);
				if (level != "error" && level != "warn" && level != "info" && level != "debug")
				{
					error = "server.log_level must be error|warn|info|debug";
					return false;
				}
				config.log_level = level;
				return true;
			}
			if (full == "server.stats_file")
			{
				config.stats_file = value;
				return true;
			}
			if (full == "server.bot_names_file")
			{
				config.bot_names_file = value;
				return true;
			}
			if (full == "server.stats_interval_sec")
			{
				return parse_u32(value, config.stats_interval_sec) || (error = "invalid stats_interval_sec", false);
			}
			if (full == "limits.max_servers_per_ip")
			{
				std::uint32_t parsed = 0;
				if (!parse_u32(value, parsed)) { error = full + " must be a number (0 = unlimited)"; return false; }
				config.limits.max_servers_per_ip = parsed;
				return true;
			}
			if (full == "limits.max_servers_per_game")
			{
				std::uint32_t parsed = 0;
				if (!parse_u32(value, parsed)) { error = full + " must be a number (0 = unlimited)"; return false; }
				config.limits.max_servers_per_game = parsed;
				return true;
			}
			if (full == "limits.ping_interval_ms")
			{
				if (!parse_u32(value, config.limits.ping_interval_ms) || config.limits.ping_interval_ms == 0)
				{
					error = full + " must be >= 1";
					return false;
				}
				return true;
			}
			if (full == "limits.ping_burst")
			{
				if (!parse_u32(value, config.limits.ping_burst) || config.limits.ping_burst == 0)
				{
					error = full + " must be >= 1";
					return false;
				}
				return true;
			}
			if (full == "limits.pending_timeout_sec")
			{
				if (!parse_u32(value, config.limits.pending_timeout_sec)) { error = "invalid " + full; return false; }
				return true;
			}
			if (full == "limits.registered_timeout_sec")
			{
				if (!parse_u32(value, config.limits.registered_timeout_sec)) { error = "invalid " + full; return false; }
				return true;
			}
			if (full == "limits.t7_min_protocol")
			{
				std::uint32_t parsed = 0;
				if (!parse_u32(value, parsed)) { error = "invalid " + full; return false; }
				config.limits.t7_min_protocol = static_cast<int>(parsed);
				return true;
			}
			if (full == "limits.bad_name_substrings")
			{
				return parse_list(value, config.limits.bad_name_substrings);
			}

			error = "unknown configuration key '" + full + "'";
			return false;
		}
	}

	bool Config::load(const std::string& path, Config& out, std::string* error)
	{
		std::ifstream file{path};
		if (!file)
		{
			if (error) *error = "cannot open config file '" + path + "'";
			return false;
		}

		std::stringstream buffer;
		buffer << file.rdbuf();
		return parse(buffer.str(), out, error);
	}

	bool Config::parse(const std::string& text, Config& out, std::string* error)
	{
		Config config{};
		std::string section;
		std::string failure;
		std::size_t line_number = 0;

		std::stringstream stream{text};
		std::string line;
		while (std::getline(stream, line))
		{
			++line_number;
			const auto cleaned = trim(line);
			if (cleaned.empty() || cleaned[0] == '#' || cleaned[0] == ';') continue;
			if (cleaned[0] == '[' && cleaned.back() == ']')
			{
				section = lower(trim(cleaned.substr(1, cleaned.size() - 2)));
				continue;
			}

			const auto equals = cleaned.find('=');
			if (equals == std::string::npos)
			{
				if (error) *error = "line " + std::to_string(line_number) + ": expected key = value";
				return false;
			}

			const auto key = lower(trim(cleaned.substr(0, equals)));
			const auto value = trim(cleaned.substr(equals + 1));
			failure.clear();
			if (!set_value(config, section, key, value, failure))
			{
				if (error) *error = "line " + std::to_string(line_number) + ": " + failure;
				return false;
			}
		}

		out = std::move(config);
		return true;
	}

	std::string Config::describe() const
	{
		std::ostringstream stream;
		stream << "bind=" << this->bind_address << ':' << this->port << '\n'
		       << "log_level=" << this->log_level << '\n'
		       << "stats_file=" << (this->stats_file.empty() ? "(disabled)" : this->stats_file) << '\n'
		       << "stats_interval_sec=" << this->stats_interval_sec << '\n'
		       << "bot_names_file=" << (this->bot_names_file.empty() ? "(built-in)" : this->bot_names_file) << '\n'
		       << "max_servers_per_ip=" << this->limits.max_servers_per_ip << " (0=unlimited)\n"
		       << "max_servers_per_game=" << this->limits.max_servers_per_game << " (0=unlimited)\n"
		       << "ping_interval_ms=" << this->limits.ping_interval_ms << '\n'
		       << "ping_burst=" << this->limits.ping_burst << '\n'
		       << "pending_timeout_sec=" << this->limits.pending_timeout_sec << '\n'
		       << "registered_timeout_sec=" << this->limits.registered_timeout_sec << '\n'
		       << "t7_min_protocol=" << this->limits.t7_min_protocol << '\n'
		       << "bad_name_substrings=" << this->limits.bad_name_substrings.size();
		return stream.str();
	}
}
