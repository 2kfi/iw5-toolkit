#include "dpmaster/address.hpp"
#include "dpmaster/master_server.hpp"
#include "test_util.hpp"

#include <chrono>
#include <sstream>
#include <string>
#include <thread>

#ifdef _WIN32
#include <winsock2.h>
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

using namespace dpmaster;

namespace
{
	constexpr auto TIMEOUT = std::chrono::seconds(3);

	int make_udp_socket(std::uint16_t& bound_port)
	{
		const auto fd = static_cast<int>(::socket(AF_INET, SOCK_DGRAM, 0));
		if (fd < 0) return -1;

		sockaddr_in local{};
		local.sin_family = AF_INET;
		local.sin_addr.s_addr = htonl(0x7F000001u);
		local.sin_port = 0;
		if (::bind(fd, reinterpret_cast<sockaddr*>(&local), sizeof(local)) != 0) return -1;

		socklen_t length = sizeof(local);
		::getsockname(fd, reinterpret_cast<sockaddr*>(&local), &length);
		bound_port = ntohs(local.sin_port);

#ifndef _WIN32
		timeval timeout{};
		timeout.tv_sec = 3;
		::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
#endif
		return fd;
	}

	bool receive_packet(const int fd, const Address& expected_from, std::string& out)
	{
		char buffer[4096];
		sockaddr_in source{};
		socklen_t length = sizeof(source);
		const auto received = ::recvfrom(fd, buffer, sizeof(buffer), 0,
		                                 reinterpret_cast<sockaddr*>(&source), &length);
		if (received <= 0) return false;
		if (expected_from.addr.sin_addr.s_addr != 0 &&
		    source.sin_addr.s_addr != expected_from.addr.sin_addr.s_addr)
		{
			return false;
		}
		out.assign(buffer, static_cast<std::size_t>(received));
		return true;
	}

	bool send_packet(const int fd, const Address& target, const std::string& data)
	{
		return ::sendto(fd, data.data(), static_cast<int>(data.size()), 0,
		                reinterpret_cast<const sockaddr*>(&target.addr),
		                sizeof(target.addr)) == static_cast<int>(data.size());
	}
}

int main()
{
	std::uint16_t game_port = 0;
	const auto game_fd = make_udp_socket(game_port);
	CHECK(game_fd >= 0);
	if (game_fd < 0) return test::finish("test_integration");

	Config config{};
	config.port = 0;
	config.bind_address = "127.0.0.1";
	config.log_level = "warn";
	config.limits.ping_interval_ms = 10;

	std::ostringstream log;
	MasterServer server{config, log};
	std::string error;
	if (!server.start(&error))
	{
		CHECK_EQ(error, std::string{});
		return test::finish("test_integration");
	}
	CHECK(server.bound_port() != 0);

	std::thread worker{[&server] { server.run(); }};

	Address master{};
	CHECK(Address::parse("127.0.0.1:" + std::to_string(server.bound_port()), 0, master));

	// 1) The game server heartbeats to the master.
	CHECK(send_packet(game_fd, master, build_packet("heartbeat", "")));

	// 2) The master pings it with getinfo <challenge>.
	std::string ping;
	CHECK(receive_packet(game_fd, master, ping));
	const auto ping_request = parse_request(ping);
	CHECK_EQ(ping_request.command, std::string{"getinfo"});
	CHECK(!ping_request.data.empty());

	// 3) The game server answers with infoResponse.
	const auto info = "\\gamename\\IW5\\protocol\\1\\hostname\\Loopback Server\\clients\\4\\bots\\1" +
	                  std::string{"\\challenge\\"} + ping_request.data;
	CHECK(send_packet(game_fd, master, build_packet("infoResponse", info)));

	// Give the master a moment to process the response.
	std::this_thread::sleep_for(std::chrono::milliseconds(100));

	// 4) A client asks for servers of a different protocol: nothing.
	std::uint16_t client_port = 0;
	const auto client_fd = make_udp_socket(client_port);
	CHECK(client_fd >= 0);

	CHECK(send_packet(client_fd, master, build_packet("getservers", "IW5 2")));
	std::string empty_response;
	CHECK(receive_packet(client_fd, master, empty_response));
	const auto empty_request = parse_request(empty_response);
	CHECK_EQ(empty_request.command, std::string{"getserversResponse"});
	CHECK_EQ(empty_request.data, (std::string{"\\EOT\0\0\0", 7}));

	// 5) The matching query returns exactly the registered endpoint, EOT terminated.
	CHECK(send_packet(client_fd, master, build_packet("getservers", "IW5 1")));
	std::string response;
	CHECK(receive_packet(client_fd, master, response));
	const auto getservers_response = parse_request(response);
	CHECK_EQ(getservers_response.command, std::string{"getserversResponse"});

	const auto& payload = getservers_response.data;
	CHECK_EQ(payload.size(), static_cast<std::size_t>(7 + 7));
	CHECK_EQ(static_cast<unsigned char>(payload[0]), 0x5Cu);
	CHECK_EQ(static_cast<unsigned char>(payload[1]), 127u);
	CHECK_EQ(static_cast<unsigned char>(payload[4]), 1u);
	CHECK_EQ(static_cast<unsigned char>(payload[5]), static_cast<unsigned char>(game_port >> 8));
	CHECK_EQ(static_cast<unsigned char>(payload[6]), static_cast<unsigned char>(game_port & 0xFF));
	CHECK_EQ(payload.substr(7), (std::string{"\\EOT\0\0\0", 7}));

	// 6) getbots is served.
	CHECK(send_packet(client_fd, master, build_packet("getbots", "")));
	std::string bots;
	CHECK(receive_packet(client_fd, master, bots));
	const auto bots_response = parse_request(bots);
	CHECK_EQ(bots_response.command, std::string{"getbotsResponse"});
	CHECK(bots_response.data.find('\n') != std::string::npos);

	server.stop();
	if (worker.joinable()) worker.join();

#ifdef _WIN32
	::closesocket(game_fd);
	::closesocket(client_fd);
#else
	::close(game_fd);
	::close(client_fd);
#endif

	return test::finish("test_integration");
}
