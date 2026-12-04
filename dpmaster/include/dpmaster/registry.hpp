#pragma once

#include <chrono>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "dpmaster/address.hpp"
#include "dpmaster/config.hpp"
#include "dpmaster/protocol.hpp"

namespace dpmaster
{
	enum class Game
	{
		unknown = 0,
		iw4,
		iw5,
		iw6,
		iw7,
		s1,
		t7,
	};

	[[nodiscard]] Game parse_game(std::string_view name);
	[[nodiscard]] const char* game_name(Game game);

	enum class ServerState
	{
		can_ping = 0,
		needs_ping,
		pinged,
	};

	struct GameServer
	{
		ServerState state{ServerState::can_ping};
		bool registered{false};
		Game game{Game::unknown};
		int protocol{};
		unsigned int clients{};
		std::string name{};
		std::string challenge{};
		InfoString info{};
		std::chrono::steady_clock::time_point heartbeat{};
	};

	class Registry
	{
	public:
		using Clock = std::chrono::steady_clock;

		explicit Registry(Limits limits) : limits_(std::move(limits)) {}

		// Registers or refreshes a game server. Returns false if the per-IP limit rejects it.
		bool heartbeat(const Address& address);

		[[nodiscard]] bool find(const Address& address, GameServer& out) const;

		void iterate(const std::function<void(const Address&, GameServer&)>& callback);

		// Validates and applies a game server's `infoResponse`. On failure `error` explains why and
		// the entry is dropped when it identifies an unknown game.
		bool apply_info_response(const Address& address, std::string_view info_string,
		                         std::string* error = nullptr);

		// Queues `getinfo <challenge>` for up to `burst` servers that need a ping.
		void schedule_pings(Clock::time_point now, std::uint32_t burst,
		                    std::vector<std::pair<Address, std::string>>& out);

		// Removes stale, disallowed and over-quota entries.
		void prune(Clock::time_point now);

		[[nodiscard]] std::vector<std::pair<Address, GameServer>> registered_servers(
			Game game, int protocol) const;

		[[nodiscard]] std::size_t size() const { return servers_.size(); }
		[[nodiscard]] std::size_t registered_count(Game game) const;

	private:
		using Map = std::unordered_map<Address, GameServer, AddressHash>;

		Limits limits_;
		Map servers_{};

		[[nodiscard]] std::size_t count_for_ip(std::uint32_t ip) const;
		[[nodiscard]] std::size_t count_for_game_ip(Game game, std::uint32_t ip) const;
	};
}
