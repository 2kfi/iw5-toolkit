#include "dpmaster/address.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sstream>

#ifndef _WIN32
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#endif

namespace dpmaster
{
	Address::Address(const sockaddr_in& value) : addr(value)
	{
	}

	bool Address::parse(const std::string& text, const std::uint16_t default_port, Address& out,
	                    std::string* error)
	{
		auto host = text;
		auto port = default_port;

		const auto colon = host.rfind(':');
		if (colon != std::string::npos)
		{
			const auto port_text = host.substr(colon + 1);
			host = host.substr(0, colon);

			char* end = nullptr;
			const auto parsed = std::strtol(port_text.c_str(), &end, 10);
			if (port_text.empty() || !end || *end != '\0' || parsed <= 0 || parsed > 65535)
			{
				if (error) *error = "invalid port in '" + text + "'";
				return false;
			}
			port = static_cast<std::uint16_t>(parsed);
		}

		if (host.empty())
		{
			if (error) *error = "empty host in '" + text + "'";
			return false;
		}

		addrinfo hints{};
		hints.ai_family = AF_INET;
		hints.ai_socktype = SOCK_DGRAM;

		addrinfo* result = nullptr;
		if (getaddrinfo(host.c_str(), nullptr, &hints, &result) != 0 || !result)
		{
			if (error) *error = "cannot resolve '" + host + "'";
			return false;
		}

		out = Address{};
		std::memcpy(&out.addr, result->ai_addr, sizeof(sockaddr_in));
		freeaddrinfo(result);
		out.addr.sin_port = htons(port);
		return true;
	}

	std::uint32_t Address::ip() const
	{
		return ntohl(addr.sin_addr.s_addr);
	}

	std::uint16_t Address::port() const
	{
		return ntohs(addr.sin_port);
	}

	void Address::set_port(const std::uint16_t port)
	{
		addr.sin_port = htons(port);
	}

	std::string Address::to_string(const bool with_port) const
	{
		char buffer[INET_ADDRSTRLEN]{};
		inet_ntop(AF_INET, &addr.sin_addr, buffer, sizeof(buffer));

		std::string result{buffer};
		if (with_port)
		{
			result += ':' + std::to_string(this->port());
		}
		return result;
	}

	bool Address::operator==(const Address& other) const
	{
		return this->addr.sin_addr.s_addr == other.addr.sin_addr.s_addr &&
		       this->addr.sin_port == other.addr.sin_port;
	}

	std::size_t AddressHash::operator()(const Address& value) const noexcept
	{
		const auto ip = value.addr.sin_addr.s_addr;
		const auto port = static_cast<std::uint32_t>(value.addr.sin_port);
		return (static_cast<std::size_t>(ip) * 31u) ^ port;
	}
}
