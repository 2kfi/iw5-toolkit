#include "iw5c/config.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

namespace iw5c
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

		bool parse_u16(const std::string& text, std::uint16_t& out)
		{
			if (text.empty()) return false;
			char* end = nullptr;
			const auto value = std::strtoul(text.c_str(), &end, 10);
			if (!end || *end != '\0' || value == 0 || value > 65535) return false;
			out = static_cast<std::uint16_t>(value);
			return true;
		}

		bool is_ipv4(const std::string& text)
		{
			unsigned int a = 0, b = 0, c = 0, d = 0;
			char extra = '\0';
			if (std::sscanf(text.c_str(), "%u.%u.%u.%u%c", &a, &b, &c, &d, &extra) != 4) return false;
			return a <= 255 && b <= 255 && c <= 255 && d <= 255;
		}

		bool is_hostname(const std::string& text)
		{
			if (text.empty() || text.size() > 253) return false;
			for (const auto chr : text)
			{
				const auto ok = std::isalnum(static_cast<unsigned char>(chr)) || chr == '.' ||
				                chr == '-' || chr == '_';
				if (!ok) return false;
			}
			return text.front() != '.' && text.back() != '.';
		}

		bool is_dvar_name(const std::string& text)
		{
			if (text.empty()) return false;
			for (const auto chr : text)
			{
				if (!std::isalnum(static_cast<unsigned char>(chr)) && chr != '_') return false;
			}
			return true;
		}

		bool is_safe_value(const std::string& text)
		{
			return text.find_first_of("\"\r\n") == std::string::npos;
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
		std::size_t line_number = 0;

		std::stringstream stream{text};
		std::string line;
		while (std::getline(stream, line))
		{
			++line_number;
			const auto cleaned = trim(line);
			if (cleaned.empty() || cleaned[0] == '#' || cleaned[0] == ';') continue;

			if (cleaned.front() == '[' && cleaned.back() == ']')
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

			const auto key = trim(cleaned.substr(0, equals));
			const auto value = trim(cleaned.substr(equals + 1));
			const auto full = section + "." + lower(key);

			if (full == "client.game")
			{
				config.game = value;
			}
			else if (full == "client.protocol")
			{
				char* end = nullptr;
				const auto parsed = std::strtol(value.c_str(), &end, 10);
				if (!end || *end != '\0' || parsed < 0 || parsed > 65535)
				{
					if (error) *error = "line " + std::to_string(line_number) + ": invalid protocol";
					return false;
				}
				config.protocol = static_cast<int>(parsed);
			}
			else if (full == "master.host")
			{
				config.master_host = value;
			}
			else if (full == "master.port")
			{
				if (!parse_u16(value, config.master_port))
				{
					if (error) *error = "line " + std::to_string(line_number) + ": master.port must be 1..65535";
					return false;
				}
			}
			else if (full == "backend.mode")
			{
				const auto mode = lower(value);
				if (mode == "official") config.backend = BackendMode::official;
				else if (mode == "custom") config.backend = BackendMode::custom;
				else
				{
					if (error) *error = "line " + std::to_string(line_number) + ": backend.mode must be official|custom";
					return false;
				}
			}
			else if (section == "backend.demonware")
			{
				config.demonware_overrides.push_back({key, value});
			}
			else if (section == "dvars")
			{
				config.dvars.push_back({key, value});
			}
			else
			{
				if (error) *error = "line " + std::to_string(line_number) + ": unknown key '" + full + "'";
				return false;
			}
		}

		if (!config.validate(error))
		{
			return false;
		}

		out = std::move(config);
		return true;
	}

	bool Config::validate(std::string* error) const
	{
		const auto fail = [error](const std::string& message)
		{
			if (error) *error = message;
			return false;
		};

		if (this->game != "IW4" && this->game != "IW5" && this->game != "IW6" &&
		    this->game != "IW7" && this->game != "S1" && this->game != "T7")
		{
			return fail("client.game must be one of IW4, IW5, IW6, IW7, S1, T7");
		}

		if (this->protocol < 0)
		{
			return fail("client.protocol must be >= 0");
		}

		if (!is_hostname(this->master_host) && !is_ipv4(this->master_host))
		{
			return fail("master.host is not a valid hostname or IPv4 address");
		}

		if (this->master_port == 0)
		{
			return fail("master.port must be 1..65535");
		}

		for (const auto& entry : this->demonware_overrides)
		{
			if (!is_hostname(entry.hostname))
			{
				return fail("invalid service hostname '" + entry.hostname + "'");
			}
			if (!is_ipv4(entry.address))
			{
				return fail("service '" + entry.hostname + "' must map to an IPv4 address");
			}
		}

		for (const auto& dvar : this->dvars)
		{
			if (!is_dvar_name(dvar.name))
			{
				return fail("invalid dvar name '" + dvar.name + "'");
			}
			if (!is_safe_value(dvar.value))
			{
				return fail("dvar '" + dvar.name + "' contains a quote or newline");
			}
		}

		return true;
	}

	std::string Config::describe() const
	{
		std::ostringstream stream;
		stream << "game=" << this->game << '\n'
		       << "protocol=" << this->protocol << '\n'
		       << "master=" << this->master_host << ':' << this->master_port << '\n'
		       << "backend=" << (this->backend == BackendMode::custom ? "custom" : "official") << '\n'
		       << "demonware_overrides=" << this->demonware_overrides.size() << '\n'
		       << "dvars=" << this->dvars.size();
		return stream.str();
	}
}
