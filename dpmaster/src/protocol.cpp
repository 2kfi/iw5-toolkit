#include "dpmaster/protocol.hpp"

#include "dpmaster/socket_compat.hpp"

#include <cstring>

namespace dpmaster
{
	namespace
	{
		constexpr std::size_t PREFIX_SIZE = 4;

		std::size_t find_separator(std::string_view packet)
		{
			for (std::size_t i = PREFIX_SIZE; i < packet.size(); ++i)
			{
				const auto chr = packet[i];
				if (chr == ' ' || chr == '\n' || chr == '\0')
				{
					return i;
				}
			}
			return std::string_view::npos;
		}
	}

	bool is_dp_packet(const std::string_view packet)
	{
		if (packet.size() <= PREFIX_SIZE) return false;
		return packet[0] == '\xFF' && packet[1] == '\xFF' && packet[2] == '\xFF' && packet[3] == '\xFF';
	}

	Request parse_request(const std::string_view packet)
	{
		if (!is_dp_packet(packet)) return {};

		const auto body = packet.substr(PREFIX_SIZE);
		const auto separator = find_separator(packet);
		const auto command_end = separator == std::string_view::npos ? body.size() : separator - PREFIX_SIZE;

		Request request{};
		request.command = std::string{body.substr(0, command_end)};
		if (separator != std::string_view::npos && separator + 1 <= packet.size())
		{
			request.data = std::string{packet.substr(separator + 1)};
		}
		return request;
	}

	std::string build_packet(const std::string_view command, const std::string_view data)
	{
		std::string packet{DP_CONNECTIONLESS_PREFIX};
		packet.append(command);
		if (!data.empty())
		{
			packet.push_back(' ');
			packet.append(data);
		}
		return packet;
	}

	std::vector<std::string> split_parameters(const std::string_view data)
	{
		std::vector<std::string> result;
		std::size_t index = 0;
		while (index < data.size())
		{
			while (index < data.size() && (data[index] == ' ' || data[index] == '\t' ||
			                               data[index] == '\r' || data[index] == '\n'))
			{
				++index;
			}
			const auto start = index;
			while (index < data.size() && data[index] != ' ' && data[index] != '\t' &&
			       data[index] != '\r' && data[index] != '\n')
			{
				++index;
			}
			if (index > start)
			{
				result.emplace_back(data.substr(start, index - start));
			}
		}
		return result;
	}

	std::vector<std::string> encode_getservers_response(const std::vector<ServerEndpoint>& servers,
	                                                    const std::size_t mtu)
	{
		std::vector<std::string> packets;
		std::string payload;

		const auto flush = [&packets, &payload](const bool last)
		{
			if (last)
			{
				payload.push_back('\\');
				payload.append("EOT");
				payload.append(3, '\0');
			}
			packets.push_back(payload);
			payload.clear();
		};

		for (const auto& server : servers)
		{
			const auto address = htonl(server.ip);
			const auto port = htons(server.port);

			payload.push_back('\\');
			payload.append(reinterpret_cast<const char*>(&address), 4);
			payload.append(reinterpret_cast<const char*>(&port), 2);

			// Matches the reference master server: flush at >= mtu, and always on the last entry.
			if (payload.size() >= mtu)
			{
				flush(false);
			}
		}

		flush(true);
		return packets;
	}

	InfoString::InfoString(const std::string_view text)
	{
		std::vector<std::string> parts;
		std::size_t index = 0;
		while (index < text.size())
		{
			if (text[index] == '\\')
			{
				++index;
				continue;
			}

			const auto next = text.find('\\', index);
			const auto end = next == std::string_view::npos ? text.size() : next;
			parts.emplace_back(text.substr(index, end - index));
			index = end;
		}

		for (std::size_t i = 0; i + 1 < parts.size(); i += 2)
		{
			entries_[parts[i]] = parts[i + 1];
		}
	}

	std::string InfoString::get(const std::string& key) const
	{
		const auto it = entries_.find(key);
		return it == entries_.end() ? std::string{} : it->second;
	}

	void InfoString::set(const std::string& key, const std::string& value)
	{
		entries_[key] = value;
	}

	const std::unordered_map<std::string, std::string>& InfoString::entries() const
	{
		return entries_;
	}
}
