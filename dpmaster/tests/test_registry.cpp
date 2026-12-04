#include "dpmaster/registry.hpp"
#include "test_util.hpp"

#include <chrono>
#include <string>

using namespace dpmaster;

namespace
{
	Address make_address(const std::uint32_t ip, const std::uint16_t port)
	{
		Address address{};
		address.addr.sin_family = AF_INET;
		address.addr.sin_addr.s_addr = htonl(ip);
		address.addr.sin_port = htons(port);
		return address;
	}

	std::string info_for(const std::string& challenge, const std::string& name = "Test Server",
	                     const Game game = Game::iw5, const int protocol = 1)
	{
		return "\\gamename\\" + std::string{game_name(game)} + "\\protocol\\" +
		       std::to_string(protocol) + "\\hostname\\" + name + "\\clients\\5\\bots\\2" +
		       "\\challenge\\" + challenge;
	}
}

int main()
{
	Limits limits{};
	limits.ping_burst = 20;
	limits.pending_timeout_sec = 120;
	limits.registered_timeout_sec = 900;

	// Heartbeat + ping + infoResponse lifecycle
	{
		Registry registry{limits};
		const auto address = make_address(0x7F000001u, 28960);
		CHECK(registry.heartbeat(address));

		GameServer server{};
		CHECK(registry.find(address, server));
		CHECK(server.state == ServerState::needs_ping);
		CHECK(!server.registered);

		std::vector<std::pair<Address, std::string>> pings;
		registry.schedule_pings(Registry::Clock::now(), 20, pings);
		CHECK_EQ(pings.size(), static_cast<std::size_t>(1));
		const auto challenge = pings.at(0).second;
		CHECK(!challenge.empty());

		CHECK(registry.find(address, server));
		CHECK(server.state == ServerState::pinged);

		std::string error;
		CHECK(registry.apply_info_response(address, info_for(challenge), &error));
		CHECK(registry.find(address, server));
		CHECK(server.registered);
		CHECK(server.game == Game::iw5);
		CHECK_EQ(server.protocol, 1);
		CHECK_EQ(server.clients, 3u); // clients - bots
		CHECK_EQ(server.name, std::string{"Test Server"});

		CHECK_EQ(registry.registered_servers(Game::iw5, 1).size(), static_cast<std::size_t>(1));
		CHECK_EQ(registry.registered_servers(Game::iw5, 2).size(), static_cast<std::size_t>(0));
		CHECK_EQ(registry.registered_servers(Game::iw4, 1).size(), static_cast<std::size_t>(0));
	}

	// Rejected responses
	{
		Registry registry{limits};
		const auto address = make_address(0x7F000001u, 28961);
		std::string error;

		CHECK(registry.heartbeat(address));
		std::vector<std::pair<Address, std::string>> pings;
		registry.schedule_pings(Registry::Clock::now(), 20, pings);
		const auto challenge = pings.at(0).second;

		CHECK(!registry.apply_info_response(address, info_for("wrong"), &error));
		CHECK_EQ(error, std::string{"challenge mismatch"});

		CHECK(!registry.apply_info_response(make_address(0x7F000002u, 1), info_for(challenge), &error));
		CHECK_EQ(error, std::string{"infoResponse without a registered entry"});

		CHECK(!registry.apply_info_response(address, "\\gamename\\XX\\challenge\\" + challenge, &error));
		CHECK(error.find("unknown gamename") != std::string::npos);
		CHECK_EQ(registry.size(), static_cast<std::size_t>(0));
	}

	// Per-IP insertion limit, 0 means unlimited
	{
		Limits limited{limits};
		limited.max_servers_per_ip = 2;
		Registry registry{limited};

		CHECK(registry.heartbeat(make_address(0x0A000001u, 1)));
		CHECK(registry.heartbeat(make_address(0x0A000001u, 2)));
		CHECK(!registry.heartbeat(make_address(0x0A000001u, 3)));
		CHECK(registry.heartbeat(make_address(0x0A000002u, 3)));
		CHECK_EQ(registry.size(), static_cast<std::size_t>(3));

		Limits unlimited{limits};
		unlimited.max_servers_per_ip = 0;
		Registry open{unlimited};
		for (std::uint16_t port = 1; port <= 50; ++port)
		{
			CHECK(open.heartbeat(make_address(0x0A000001u, port)));
		}
		CHECK_EQ(open.size(), static_cast<std::size_t>(50));
	}

	// Per-IP per-game cap applied during prune
	{
		Limits limited{limits};
		limited.max_servers_per_game = 2;
		Registry registry{limited};

		const auto now = Registry::Clock::now();
		for (std::uint16_t port = 1; port <= 3; ++port)
		{
			const auto address = make_address(0xC0A80001u, port);
			registry.heartbeat(address);
			std::vector<std::pair<Address, std::string>> pings;
			registry.schedule_pings(now, 20, pings);
			const auto challenge = pings.back().second;
			CHECK(registry.apply_info_response(address, info_for(challenge)));
		}

		CHECK_EQ(registry.registered_count(Game::iw5), static_cast<std::size_t>(3));
		registry.prune(now);
		CHECK_EQ(registry.registered_count(Game::iw5), static_cast<std::size_t>(2));
	}

	// Bad names and T7 protocol floor
	{
		Registry registry{limits};
		const auto now = Registry::Clock::now();

		const auto bad = make_address(0x0A00000Au, 1);
		registry.heartbeat(bad);
		std::vector<std::pair<Address, std::string>> pings;
		registry.schedule_pings(now, 20, pings);
		CHECK(registry.apply_info_response(bad, info_for(pings.back().second, "join discord.gg/x")));

		const auto t7 = make_address(0x0A00000Bu, 1);
		registry.heartbeat(t7);
		registry.schedule_pings(now, 20, pings);
		CHECK(registry.apply_info_response(t7, info_for(pings.back().second, "Old T7", Game::t7, 3)));

		const auto good = make_address(0x0A00000Cu, 1);
		registry.heartbeat(good);
		registry.schedule_pings(now, 20, pings);
		CHECK(registry.apply_info_response(good, info_for(pings.back().second, "Fine", Game::t7, 7)));

		registry.prune(now);
		CHECK_EQ(registry.registered_count(Game::iw5), static_cast<std::size_t>(0));
		CHECK_EQ(registry.registered_count(Game::t7), static_cast<std::size_t>(1));
	}

	// Expiry of unanswered pings and stale registrations
	{
		Limits fast{limits};
		fast.pending_timeout_sec = 2;
		fast.registered_timeout_sec = 5;
		Registry registry{fast};

		const auto address = make_address(0x0A00000Du, 1);
		const auto start = Registry::Clock::now();
		registry.heartbeat(address);

		std::vector<std::pair<Address, std::string>> pings;
		registry.schedule_pings(start, 20, pings);
		CHECK_EQ(registry.size(), static_cast<std::size_t>(1));

		registry.prune(start + std::chrono::seconds(3));
		CHECK_EQ(registry.size(), static_cast<std::size_t>(0));
	}

	// Heartbeat refresh loop keeps a registration alive
	{
		Registry registry{limits};
		const auto address = make_address(0x0A00000Eu, 1);
		const auto start = Registry::Clock::now();

		registry.heartbeat(address);
		std::vector<std::pair<Address, std::string>> pings;
		registry.schedule_pings(start, 20, pings);
		CHECK(registry.apply_info_response(address, info_for(pings.back().second)));

		CHECK(registry.heartbeat(address)); // can_ping -> needs_ping with a fresh timestamp
		GameServer server{};
		CHECK(registry.find(address, server));
		CHECK(server.state == ServerState::needs_ping);
		CHECK(server.registered); // registration flag survives, refreshed by the next infoResponse
	}

	return test::finish("test_registry");
}
