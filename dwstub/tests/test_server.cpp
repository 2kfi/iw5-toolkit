#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>

#include "dwstub/server.hpp"
#include "test_util.hpp"

#ifdef _WIN32
#include <winsock2.h>
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace
{
	int dial(const std::uint16_t port)
	{
		const auto fd = static_cast<int>(::socket(AF_INET, SOCK_STREAM, 0));
		if (fd < 0) return -1;

		sockaddr_in address{};
		address.sin_family = AF_INET;
		address.sin_port = htons(port);
		::inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);

		for (int attempt = 0; attempt < 50; ++attempt)
		{
			if (::connect(fd, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == 0)
			{
				return fd;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(20));
		}
		return fd;
	}

	void hang_up(const int fd)
	{
		if (fd < 0) return;
#ifdef _WIN32
		::closesocket(static_cast<SOCKET>(fd));
#else
		::close(fd);
#endif
	}

	std::string read_file(const std::filesystem::path& path)
	{
		std::ifstream file{path, std::ios::binary};
		return std::string{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
	}
}

int main()
{
	using namespace std::chrono_literals;

	const auto root = std::filesystem::temp_directory_path() / "dwstub-tests";
	std::filesystem::remove_all(root);

	// --- capture ---
	{
		const auto dir = root / "capture";
		dwstub::Config config{};
		config.bind_address = "127.0.0.1";
		config.port = 0;
		config.output_dir = dir.string();
		config.log_level = "debug";

		std::ostringstream log;
		dwstub::StubServer server{config, log};
		std::string error;
		CHECK(server.start(&error));
		if (!error.empty()) std::cerr << "start: " << error << '\n';
		CHECK(server.port() != 0);

		const std::string frame = std::string("\x05\x00\x00\x00\x00\x07" "abcd", 10);
		const auto fd = dial(server.port());
		CHECK(fd >= 0);
		::send(fd, frame.data(), static_cast<int>(frame.size()), 0);

		for (int i = 0; i < 100; ++i)
		{
			server.poll(20);
			if (!server.sessions().empty() && server.sessions()[0].bytes >= frame.size()) break;
		}

		CHECK_EQ(server.sessions().size(), 1u);
		CHECK_EQ(server.sessions()[0].bytes, frame.size());
		CHECK_EQ(server.sessions()[0].frames, 1u);
		CHECK_EQ(server.last_bytes(), frame);

		CHECK(std::filesystem::exists(dir / "conn-1.bin"));
		CHECK_EQ(read_file(dir / "conn-1.bin"), frame);

		const auto session = read_file(dir / "session.log");
		CHECK(session.find("candidate") != std::string::npos || session.find("[frame]") != std::string::npos);
		CHECK(session.find("[decode]") == std::string::npos);

		hang_up(fd);
	}

	// --- canned reply on connect ---
	{
		const auto dir = root / "reply";
		std::filesystem::create_directories(dir);
		std::ofstream{dir / "replies.hex"} << "de ad be ef\n";

		dwstub::Config config{};
		config.bind_address = "127.0.0.1";
		config.port = 0;
		config.output_dir = dir.string();
		config.reply_hex_file = (dir / "replies.hex").string();
		config.reply_on = "connect";
		config.log_level = "debug";

		std::ostringstream log;
		dwstub::StubServer server{config, log};
		std::string error;
		CHECK(server.start(&error));
		if (!error.empty()) std::cerr << "start2: " << error << '\n';

		const auto fd = dial(server.port());
		CHECK(fd >= 0);

		timeval timeout{};
		timeout.tv_sec = 2;
		::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO,
#ifdef _WIN32
		             reinterpret_cast<const char*>(&timeout),
#else
		             &timeout,
#endif
		             sizeof(timeout));

		server.poll(20);

		char buffer[8]{};
		const auto received = ::recv(fd, buffer, sizeof(buffer), 0);
		CHECK_EQ(received, 4);
		CHECK_EQ(std::string(buffer, received > 0 ? static_cast<std::size_t>(received) : 0),
		         std::string("\xde\xad\xbe\xef", 4));

		hang_up(fd);
	}

	std::filesystem::remove_all(root);
	return test::finish("test_server");
}
