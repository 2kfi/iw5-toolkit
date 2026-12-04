#include "dpmaster/registry.hpp"

#include <algorithm>
#include <cctype>

namespace dpmaster
{
	namespace
	{
		std::string lower(std::string value)
		{
			std::transform(value.begin(), value.end(), value.begin(),
			               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return value;
		}

		int to_int(const std::string& text)
		{
			if (text.empty()) return 0;
			char* end = nullptr;
			const auto value = std::strtol(text.c_str(), &end, 10);
			return end && *end == '\0' ? static_cast<int>(value) : 0;
		}
	}

	Game parse_game(const std::string_view name)
	{
		if (name == "IW4") return Game::iw4;
		if (name == "IW5") return Game::iw5;
		if (name == "IW6") return Game::iw6;
		if (name == "IW7") return Game::iw7;
		if (name == "S1") return Game::s1;
		if (name == "T7") return Game::t7;
		return Game::unknown;
	}

	const char* game_name(const Game game)
	{
		switch (game)
		{
		case Game::iw4: return "IW4";
		case Game::iw5: return "IW5";
		case Game::iw6: return "IW6";
		case Game::iw7: return "IW7";
		case Game::s1: return "S1";
		case Game::t7: return "T7";
		default: return "Unknown";
		}
	}

	std::size_t Registry::count_for_ip(const std::uint32_t ip) const
	{
		std::size_t count = 0;
		for (const auto& entry : servers_)
		{
			if (entry.first.ip() == ip) ++count;
		}
		return count;
	}

	std::size_t Registry::count_for_game_ip(const Game game, const std::uint32_t ip) const
	{
		std::size_t count = 0;
		for (const auto& entry : servers_)
		{
			if (entry.first.ip() == ip && entry.second.game == game) ++count;
		}
		return count;
	}

	bool Registry::heartbeat(const Address& address)
	{
		const auto existing = servers_.find(address);
		if (existing != servers_.end())
		{
			if (existing->second.state == ServerState::can_ping)
			{
				existing->second.heartbeat = Clock::now();
				existing->second.state = ServerState::needs_ping;
			}
			return true;
		}

		if (limits_.max_servers_per_ip != 0 && count_for_ip(address.ip()) >= limits_.max_servers_per_ip)
		{
			return false;
		}

		GameServer server{};
		server.heartbeat = Clock::now();
		server.state = ServerState::needs_ping;
		servers_.emplace(address, std::move(server));
		return true;
	}

	bool Registry::find(const Address& address, GameServer& out) const
	{
		const auto it = servers_.find(address);
		if (it == servers_.end()) return false;
		out = it->second;
		return true;
	}

	void Registry::iterate(const std::function<void(const Address&, GameServer&)>& callback)
	{
		for (auto& entry : servers_)
		{
			callback(entry.first, entry.second);
		}
	}

	bool Registry::apply_info_response(const Address& address, const std::string_view info_string,
	                                   std::string* error)
	{
		const auto it = servers_.find(address);
		if (it == servers_.end())
		{
			if (error) *error = "infoResponse without a registered entry";
			return false;
		}

		auto& server = it->second;
		const InfoString info{info_string};
		const auto game = parse_game(info.get("gamename"));

		if (game == Game::unknown)
		{
			servers_.erase(it);
			if (error) *error = "unknown gamename '" + info.get("gamename") + "'";
			return false;
		}

		if (server.state != ServerState::pinged)
		{
			if (error) *error = "stray infoResponse";
			return false;
		}

		if (info.get("challenge") != server.challenge)
		{
			if (error) *error = "challenge mismatch";
			return false;
		}

		const auto player_count = to_int(info.get("clients"));
		const auto bot_count = to_int(info.get("bots"));
		const auto real_players = std::clamp(player_count - bot_count, 0, 18);

		server.registered = true;
		server.game = game;
		server.state = ServerState::can_ping;
		server.protocol = to_int(info.get("protocol"));
		server.clients = static_cast<unsigned int>(real_players);
		server.name = info.get("hostname");
		server.heartbeat = Clock::now();
		server.info = info;
		return true;
	}

	void Registry::schedule_pings(const Clock::time_point now, const std::uint32_t burst,
	                              std::vector<std::pair<Address, std::string>>& out)
	{
		std::uint32_t count = 0;
		for (auto& entry : servers_)
		{
			if (entry.second.state != ServerState::needs_ping) continue;

			auto& server = entry.second;
			server.state = ServerState::pinged;
			server.challenge = "rea-" + std::to_string(now.time_since_epoch().count()) + "-" +
			                   std::to_string(out.size());
			server.heartbeat = now;

			out.emplace_back(entry.first, server.challenge);
			if (++count >= burst) break;
		}
	}

	void Registry::prune(const Clock::time_point now)
	{
		const auto pending = std::chrono::seconds(limits_.pending_timeout_sec);
		const auto registered = std::chrono::seconds(limits_.registered_timeout_sec);

		std::unordered_map<std::uint32_t, std::unordered_map<Game, std::size_t>> per_game_ip;

		for (auto it = servers_.begin(); it != servers_.end();)
		{
			auto& server = it->second;
			const auto age = now - server.heartbeat;

			const bool expired = server.state == ServerState::pinged ? age > pending : age > registered;
			if (expired)
			{
				it = servers_.erase(it);
				continue;
			}

			if (server.game == Game::t7 && server.protocol < limits_.t7_min_protocol)
			{
				it = servers_.erase(it);
				continue;
			}

			if (server.registered)
			{
				const auto name = lower(server.name);
				bool blocked = false;
				for (const auto& needle : limits_.bad_name_substrings)
				{
					if (!needle.empty() && name.find(needle) != std::string::npos)
					{
						blocked = true;
						break;
					}
				}
				if (blocked)
				{
					it = servers_.erase(it);
					continue;
				}

				if (limits_.max_servers_per_game != 0)
				{
					auto& counter = per_game_ip[it->first.ip()][server.game];
					if (++counter > limits_.max_servers_per_game)
					{
						it = servers_.erase(it);
						continue;
					}
				}
			}

			++it;
		}
	}

	std::vector<std::pair<Address, GameServer>> Registry::registered_servers(const Game game,
	                                                                        const int protocol) const
	{
		std::vector<std::pair<Address, GameServer>> result;
		for (const auto& entry : servers_)
		{
			if (entry.second.registered && entry.second.game == game &&
			    entry.second.protocol == protocol)
			{
				result.emplace_back(entry.first, entry.second);
			}
		}

		std::sort(result.begin(), result.end(), [](const auto& a, const auto& b)
		{
			return a.first.addr.sin_addr.s_addr < b.first.addr.sin_addr.s_addr;
		});
		return result;
	}

	std::size_t Registry::registered_count(const Game game) const
	{
		std::size_t count = 0;
		for (const auto& entry : servers_)
		{
			if (entry.second.registered && entry.second.game == game) ++count;
		}
		return count;
	}
}
