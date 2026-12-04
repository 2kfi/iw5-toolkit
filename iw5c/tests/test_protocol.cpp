#include "iw5c/protocol.hpp"
#include "test_util.hpp"

#include <string>
#include <vector>

using namespace iw5c;

namespace
{
	std::string entry(const unsigned int a, const unsigned int d, const std::uint16_t port)
	{
		unsigned char bytes[7]{};
		bytes[0] = '\\';
		bytes[1] = static_cast<unsigned char>(a);
		bytes[2] = 0;
		bytes[3] = 0;
		bytes[4] = static_cast<unsigned char>(d);
		bytes[5] = static_cast<unsigned char>(port >> 8);
		bytes[6] = static_cast<unsigned char>(port & 0xFF);
		return std::string(reinterpret_cast<const char*>(bytes), sizeof(bytes));
	}

	std::string eot()
	{
		return std::string{"\\EOT\0\0\0", 7};
	}
}

int main()
{
	// Request framing matches the DP master protocol.
	CHECK_EQ(build_request("getservers", "IW5 1"), (std::string{"\xFF\xFF\xFF\xFFgetservers IW5 1", 20}));
	CHECK_EQ(build_request("getbots", ""), (std::string{"\xFF\xFF\xFF\xFFgetbots", 11}));

	// Single server + EOT
	{
		std::vector<ServerEndpoint> servers;
		bool eot_seen = false;
		CHECK(decode_getservers_response(entry(127, 1, 28960) + eot(), servers, eot_seen));
		CHECK(eot_seen);
		CHECK_EQ(servers.size(), static_cast<std::size_t>(1));
		CHECK_EQ(servers.at(0).ip, 0x7F000001u);
		CHECK_EQ(servers.at(0).port, static_cast<std::uint16_t>(28960));
	}

	// Multiple servers, empty list, and missing EOT
	{
		std::vector<ServerEndpoint> servers;
		bool eot_seen = false;
		CHECK(decode_getservers_response(entry(10, 1, 1) + entry(10, 2, 2) + eot(), servers, eot_seen));
		CHECK_EQ(servers.size(), static_cast<std::size_t>(2));
		CHECK(eot_seen);

		servers.clear();
		CHECK(decode_getservers_response(eot(), servers, eot_seen));
		CHECK(eot_seen);
		CHECK(servers.empty());

		CHECK(decode_getservers_response(entry(10, 1, 1), servers, eot_seen));
		CHECK(!eot_seen); // tolerated: caller reports an incomplete listing
	}

	// Truncation is rejected
	{
		std::vector<ServerEndpoint> servers;
		bool eot_seen = false;
		const auto short_entry = entry(10, 1, 1).substr(0, 5);
		CHECK(!decode_getservers_response(short_entry, servers, eot_seen));
		CHECK(!decode_getservers_response("not-a-\\entry", servers, eot_seen));
	}

	return test::finish("test_protocol");
}
