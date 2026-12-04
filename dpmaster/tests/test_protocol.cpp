#include "dpmaster/protocol.hpp"
#include "test_util.hpp"

#include <string>
#include <vector>

using namespace dpmaster;

namespace
{
	bool ends_with_eot(const std::string& payload)
	{
		static const std::string eot{"\\EOT\0\0\0", 7};
		return payload.size() >= eot.size() &&
		       payload.compare(payload.size() - eot.size(), eot.size(), eot) == 0;
	}
}

int main()
{
	// Packet framing
	const auto packet = build_packet("getservers", "IW5 1");
	CHECK_EQ(packet.size(), 4 + 10 + 1 + 5);
	CHECK(is_dp_packet(packet));
	CHECK(!is_dp_packet("\xFF\xFF\xFF"));
	CHECK(!is_dp_packet("getservers IW5 1"));

	const auto request = parse_request(packet);
	CHECK_EQ(request.command, std::string{"getservers"});
	CHECK_EQ(request.data, std::string{"IW5 1"});

	const auto no_data = parse_request(build_packet("heartbeat", ""));
	CHECK_EQ(no_data.command, std::string{"heartbeat"});
	CHECK(no_data.data.empty());

	// Parameter splitting
	const auto params = split_parameters("IW5   1 \r\n");
	CHECK_EQ(params.size(), static_cast<std::size_t>(2));
	CHECK_EQ(params.at(0), std::string{"IW5"});
	CHECK_EQ(params.at(1), std::string{"1"});

	// Empty list still terminates with EOT
	{
		const auto packets = encode_getservers_response({});
		CHECK_EQ(packets.size(), static_cast<std::size_t>(1));
		CHECK(ends_with_eot(packets.at(0)));
		CHECK_EQ(packets.at(0), (std::string{"\\EOT\0\0\0", 7}));
	}

	// Single entry: '\' + ip(4, network order) + port(2, network order)
	{
		const auto packets = encode_getservers_response({{0x7F000001u, 8080}});
		CHECK_EQ(packets.size(), static_cast<std::size_t>(1));
		const auto& payload = packets.at(0);
		CHECK_EQ(payload.size(), static_cast<std::size_t>(7 + 7));
		CHECK_EQ(static_cast<unsigned char>(payload[0]), 0x5Cu);
		CHECK_EQ(static_cast<unsigned char>(payload[1]), 0x7Fu);
		CHECK_EQ(static_cast<unsigned char>(payload[2]), 0x00u);
		CHECK_EQ(static_cast<unsigned char>(payload[3]), 0x00u);
		CHECK_EQ(static_cast<unsigned char>(payload[4]), 0x01u);
		CHECK_EQ(static_cast<unsigned char>(payload[5]), 0x1Fu); // 8080 >> 8
		CHECK_EQ(static_cast<unsigned char>(payload[6]), 0x90u);
		CHECK(ends_with_eot(payload));
	}

	// Chunking: 300 servers, only the final packet carries EOT
	{
		std::vector<ServerEndpoint> servers;
		for (std::uint32_t i = 0; i < 300; ++i)
		{
			servers.push_back({0x0A000000u + i, static_cast<std::uint16_t>(28960)});
		}

		const auto packets = encode_getservers_response(servers, 1400);
		CHECK(packets.size() > 1);

		std::size_t entries = 0;
		for (std::size_t i = 0; i < packets.size(); ++i)
		{
			const auto& payload = packets.at(i);
			const bool last = i + 1 == packets.size();
			CHECK(ends_with_eot(payload) == last);
			// The reference implementation flushes at >= mtu, so one entry may overshoot.
			constexpr std::size_t wire_entry = DP_ENTRY_SIZE + 1; // '\\' + ip + port
			CHECK(payload.size() <= 1400 + wire_entry);

			const auto body = last ? payload.size() - 7 : payload.size();
			CHECK_EQ(body % wire_entry, static_cast<std::size_t>(0));
			entries += body / wire_entry;
		}
		CHECK_EQ(entries, static_cast<std::size_t>(300));
	}

	// Info string
	{
		const InfoString info{"\\gamename\\IW5\\protocol\\1\\hostname\\My Server\\clients\\4\\bots\\1"};
		CHECK_EQ(info.get("gamename"), std::string{"IW5"});
		CHECK_EQ(info.get("hostname"), std::string{"My Server"});
		CHECK_EQ(info.get("clients"), std::string{"4"});
		CHECK_EQ(info.get("missing"), std::string{});

		const InfoString empty{""};
		CHECK(empty.entries().empty());
	}

	return test::finish("test_protocol");
}
