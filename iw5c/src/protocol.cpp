#include "iw5c/protocol.hpp"

#include <chrono>
#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

namespace iw5c
{
	std::string build_request(const std::string_view command, const std::string_view data)
	{
		std::string packet{DP_PREFIX};
		packet.append(command);
		if (!data.empty())
		{
			packet.push_back(' ');
			packet.append(data);
		}
		return packet;
	}

	bool decode_getservers_response(const std::string_view payload,
	                                std::vector<ServerEndpoint>& servers, bool& saw_eot)
	{
		saw_eot = false;
		std::size_t index = 0;

		while (index < payload.size())
		{
			if (payload[index] != '\\')
			{
				return false;
			}
			++index;

			if (index + 3 <= payload.size() && payload.compare(index, 3, "EOT") == 0)
			{
				saw_eot = true;
				return true;
			}

			if (index + 6 > payload.size())
			{
				return false;
			}

			std::uint32_t address = 0;
			std::uint16_t port = 0;
			std::memcpy(&address, payload.data() + index, 4);
			std::memcpy(&port, payload.data() + index + 4, 2);

			servers.push_back({ntohl(address), ntohs(port)});
			index += 6;
		}

		return true;
	}

	ProbeResult probe_master(const Config& config, const int timeout_ms)
	{
		ProbeResult result{};

#ifdef _WIN32
		WSADATA data{};
		if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
		{
			result.error = "WSAStartup failed";
			return result;
		}
#endif

		addrinfo hints{};
		hints.ai_family = AF_INET;
		hints.ai_socktype = SOCK_DGRAM;

		addrinfo* resolved = nullptr;
		const auto port_text = std::to_string(config.master_port);
		if (getaddrinfo(config.master_host.c_str(), port_text.c_str(), &hints, &resolved) != 0 || !resolved)
		{
			result.error = "cannot resolve master host '" + config.master_host + "'";
			return result;
		}

		const auto fd = static_cast<int>(::socket(AF_INET, SOCK_DGRAM, 0));
		if (fd < 0)
		{
			freeaddrinfo(resolved);
			result.error = "cannot create UDP socket";
			return result;
		}

#ifndef _WIN32
		timeval timeout{};
		timeout.tv_sec = timeout_ms / 1000;
		timeout.tv_usec = (timeout_ms % 1000) * 1000;
		::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
#else
		DWORD timeout = static_cast<DWORD>(timeout_ms);
		::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
#endif

		const auto request = build_request("getservers", config.game + " " + std::to_string(config.protocol));
		const auto sent = ::sendto(fd, request.data(), static_cast<int>(request.size()), 0,
		                           resolved->ai_addr, static_cast<int>(resolved->ai_addrlen));
		freeaddrinfo(resolved);

		if (sent != static_cast<int>(request.size()))
		{
			result.error = "failed to send getservers request";
#ifdef _WIN32
			::closesocket(fd);
#else
			::close(fd);
#endif
			return result;
		}

		char buffer[4096];
		while (true)
		{
			const auto received = ::recv(fd, buffer, sizeof(buffer), 0);
			if (received <= 0) break;

			std::string_view packet{buffer, static_cast<std::size_t>(received)};
			if (packet.size() <= DP_PREFIX.size() || packet.substr(0, 4) != DP_PREFIX) continue;

			packet.remove_prefix(4);
			const auto space = packet.find(' ');
			const auto command = space == std::string_view::npos ? packet : packet.substr(0, space);
			if (command != "getserversResponse") continue;

			const auto payload = space == std::string_view::npos ? std::string_view{} : packet.substr(space + 1);
			result.responded = true;

			if (!decode_getservers_response(payload, result.servers, result.saw_eot))
			{
				result.error = "malformed getserversResponse payload";
				break;
			}

			if (result.saw_eot) break;
		}

		if (!result.responded)
		{
			result.error = "no response from master server within " + std::to_string(timeout_ms) + " ms";
		}

#ifdef _WIN32
		::closesocket(fd);
#else
		::close(fd);
#endif
		return result;
	}
}
