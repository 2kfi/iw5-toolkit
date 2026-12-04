#pragma once

// Socket types and helpers that work on both POSIX and Windows.
//
// The capture stub is used next to the game on both platforms, so the socket layer sits behind
// this small compatibility header.

#include <string>

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

namespace dwstub
{
	using socket_t = SOCKET;

	inline constexpr socket_t invalid_socket = INVALID_SOCKET;

	inline int close_socket(const socket_t socket) { return closesocket(socket); }
	inline int last_socket_error() { return WSAGetLastError(); }

	inline void ensure_network_stack()
	{
		static const int result = []()
		{
			WSADATA data{};
			return WSAStartup(MAKEWORD(2, 2), &data);
		}();
		(void)result;
	}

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
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

namespace dwstub
{
	using socket_t = int;

	inline constexpr socket_t invalid_socket = -1;

	inline int close_socket(const socket_t socket) { return close(socket); }
	inline int last_socket_error() { return errno; }
	inline void ensure_network_stack() {}
	inline std::string socket_error_message(const int code) { return std::strerror(code); }
}

#endif
