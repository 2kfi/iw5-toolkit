#pragma once

// Socket types and helpers that work on both POSIX and Windows.
//
// The master server has to run on the same platforms as the game servers it serves, and Windows
// is one of them, so the socket layer is kept behind this small compatibility header.

#include <string>

#ifdef _WIN32

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

namespace dpmaster
{
	using socket_t = SOCKET;

	inline constexpr socket_t invalid_socket = INVALID_SOCKET;

	inline int close_socket(const socket_t socket) { return closesocket(socket); }
	inline int last_socket_error() { return WSAGetLastError(); }

	// Winsock has to be started before the first socket call.
	inline void ensure_network_stack()
	{
		static const int result = []()
		{
			WSADATA data{};
			return WSAStartup(MAKEWORD(2, 2), &data);
		}();
		(void)result;
	}

	// Winsock has no errno. The message is formatted from the socket error code.
	inline std::string socket_error_message(const int code)
	{
		char* buffer = nullptr;
		const auto size = FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM
		                                     | FORMAT_MESSAGE_IGNORE_INSERTS,
		                                 nullptr, static_cast<DWORD>(code),
		                                 MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), reinterpret_cast<char*>(&buffer),
		                                 0, nullptr);

		std::string message = size ? std::string(buffer, size) : std::string("socket error ");
		if (buffer) LocalFree(buffer);

		while (!message.empty() && (message.back() == '\r' || message.back() == '\n'))
		{
			message.pop_back();
		}
		return message;
	}
}

#else

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace dpmaster
{
	using socket_t = int;

	inline constexpr socket_t invalid_socket = -1;

	inline int close_socket(const socket_t socket) { return close(socket); }
	inline int last_socket_error() { return errno; }
	inline void ensure_network_stack() {}
	inline std::string socket_error_message(const int code) { return std::strerror(code); }
}

#endif
