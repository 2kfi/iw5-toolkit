#include "dwstub/config.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace dwstub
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

		bool set_value(Config& config, const std::string& section, const std::string& key,
		               const std::string& value, std::string& error)
		{
			const auto full = section + "." + key;

			if (full == "stub.bind")
			{
				config.bind_address = value;
				return true;
			}
			if (full == "stub.port")
			{
				std::uint32_t port = 0;
				if (!parse_u32(value, port) || port == 0 || port > 65535)
				{
					error = "stub.port must be 1..65535";
					return false;
				}
				config.port = static_cast<std::uint16_t>(port);
				return true;
			}
			if (full == "stub.max_frame_bytes")
			{
				std::uint32_t bytes = 0;
				if (!parse_u32(value, bytes) || bytes == 0)
				{
					error = "stub.max_frame_bytes must be >= 1";
					return false;
				}
				config.max_frame_bytes = bytes;
				return true;
			}
			if (full == "stub.output_dir")
			{
				config.output_dir = value;
				return true;
			}
			if (full == "stub.reply_hex_file")
			{
				config.reply_hex_file = value;
				return true;
			}
			if (full == "stub.reply_on")
			{
				const auto mode = lower(value);
				if (mode != "never" && mode != "connect" && mode != "data")
				{
					error = "stub.reply_on must be never|connect|data";
					return false;
				}
				config.reply_on = mode;
				return true;
			}
			if (full == "stub.log_level")
			{
				const auto level = lower(value);
				if (level != "error" && level != "warn" && level != "info" && level != "debug")
				{
					error = "stub.log_level must be error|warn|info|debug";
					return false;
				}
				config.log_level = level;
				return true;
			}

			error = "unknown configuration key '" + full + "'";
			return false;
		}
	}

	bool parse_hex(const std::string& text, std::string& out)
	{
		out.clear();
		int high = -1;
		for (const char ch : text)
		{
			if (ch == ' ' || ch == '\t' || ch == ':' || ch == '-' || ch == '\r' || ch == '\n') continue;

			int value = -1;
			if (ch >= '0' && ch <= '9') value = ch - '0';
			else if (ch >= 'a' && ch <= 'f') value = ch - 'a' + 10;
			else if (ch >= 'A' && ch <= 'F') value = ch - 'A' + 10;
			else { out.clear(); return false; }

			if (high < 0)
			{
				high = value;
			}
			else
			{
				out.push_back(static_cast<char>((high << 4) | value));
				high = -1;
			}
		}

		if (high >= 0)
		{
			out.clear();
			return false;
		}
		return true;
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

		if (config.reply_on != "never" && config.reply_hex_file.empty())
		{
			if (error) *error = "stub.reply_on requires stub.reply_hex_file";
			return false;
		}

		out = std::move(config);
		return true;
	}

	std::string Config::describe() const
	{
		std::ostringstream stream;
		stream << "bind=" << this->bind_address << ':' << this->port << '\n'
		       << "max_frame_bytes=" << this->max_frame_bytes << '\n'
		       << "output_dir=" << this->output_dir << '\n'
		       << "reply_on=" << this->reply_on << '\n'
		       << "reply_hex_file=" << (this->reply_hex_file.empty() ? "(none)" : this->reply_hex_file)
		       << '\n'
		       << "log_level=" << this->log_level;
		return stream.str();
	}
}
