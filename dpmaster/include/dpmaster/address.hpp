#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <netinet/in.h>
#endif

namespace dpmaster
{
	// IPv4 endpoint. `port` and `ip` are host byte order; the sockaddr is network order.
	struct Address
	{
		sockaddr_in addr{};

		Address() = default;
		explicit Address(const sockaddr_in& value);

		// Accepts "a.b.c.d", "hostname", optionally followed by ":port".
		static bool parse(const std::string& text, std::uint16_t default_port, Address& out,
		                  std::string* error = nullptr);

		[[nodiscard]] std::uint32_t ip() const;
		[[nodiscard]] std::uint16_t port() const;
		void set_port(std::uint16_t port);

		[[nodiscard]] std::string to_string(bool with_port = true) const;

		bool operator==(const Address& other) const;
		bool operator!=(const Address& other) const { return !(*this == other); }
	};

	struct AddressHash
	{
		std::size_t operator()(const Address& value) const noexcept;
	};
}
