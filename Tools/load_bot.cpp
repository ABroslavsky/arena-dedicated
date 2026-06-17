#include "Core/Time.hpp"
#include "Net/Packet.hpp"
#include "Net/ProtocolCodec.hpp"
#include "Net/ReliabilityLayer.hpp"
#include "Net/SocketAddress.hpp"
#include "Net/UdpSocket.hpp"

#include <atomic>
#include <cstring>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <vector>

using Arena::Core::Time;
using namespace Arena::Net;

namespace
{

	struct BotStats
	{
		std::atomic<std::uint64_t> packets_sent{0};
		std::atomic<std::uint64_t> packets_received{0};
	};

	void SendPacket(UdpSocket& socket, const SocketAddress& destination, PacketType type, std::uint32_t client_id,
	                std::uint32_t tick, const std::uint8_t* payload, std::size_t payload_size,
	                ReliabilityLayer& reliability)
	{
		if (IsReliablePacket(type))
		{
			reliability.SendReliable(type, client_id, tick, payload, payload_size);
			return;
		}
		const PacketHeader header =
		    ProtocolCodec::MakeHeader(type, client_id, tick, static_cast<std::uint16_t>(payload_size), 0, 0);
		std::array<std::uint8_t, kMaxPacketSize> buffer{};
		const std::size_t size = ProtocolCodec::Encode(header, std::span<const std::uint8_t>(payload, payload_size),
		                                               buffer.data(), buffer.size());
		socket.SendTo(buffer.data(), size, destination);
	}

	void RunBot(const std::string& host, std::uint16_t port, int bot_id, BotStats& stats, std::atomic<bool>& running)
	{
		UdpSocket socket;
		socket.SetNonBlocking();
		const SocketAddress server = SocketAddress::FromIpv4Port(host, port);
		Time clock;
		ReliabilityLayer reliability;
		reliability.SetClock(&clock);
		reliability.SetSendCallback([&](const std::uint8_t* data, std::size_t size)
		{
			socket.SendTo(data, size, server);
			++stats.packets_sent;
		});
		std::array<std::uint8_t, kMaxPacketSize> buffer{};
		std::uint32_t client_id = 0;
		bool joined = false;
		ClientHelloPayload hello{};
		hello.protocol_version = kPacketVersion;
		SendPacket(socket, server, PacketType::ClientHello, 0, 0, reinterpret_cast<const std::uint8_t*>(&hello),
		           sizeof(hello), reliability);
		std::mt19937 rng(static_cast<std::uint32_t>(bot_id + 1));
		std::uniform_real_distribution<float> direction(-1.0f, 1.0f);
		std::uniform_int_distribution<int> action(0, 10);
		for (int attempt = 0; attempt < 200 && running.load() && !joined; ++attempt)
		{
			reliability.ProcessRetransmits();
			SocketAddress source;
			const ssize_t bytes = socket.RecvFrom(buffer.data(), buffer.size(), source);
			if (bytes > 0)
			{
				++stats.packets_received;
				const auto packet = ProtocolCodec::Decode(
				    std::span<const std::uint8_t>(buffer.data(), static_cast<std::size_t>(bytes)));
				if (!packet.has_value())
				{
					continue;
				}
				reliability.OnReceive(packet->header, packet->payload.data(), packet->header.payload_size);
				const PacketType type = static_cast<PacketType>(packet->header.type);
				if (type == PacketType::ServerChallenge)
				{
					ClientJoinPayload join{};
					std::memset(join.nickname, 0, sizeof(join.nickname));
					const std::string nickname = "bot" + std::to_string(bot_id);
					std::strncpy(join.nickname, nickname.c_str(), sizeof(join.nickname) - 1);
					SendPacket(socket, server, PacketType::ClientJoin, packet->header.client_id, 0,
					           reinterpret_cast<const std::uint8_t*>(&join), sizeof(join), reliability);
				}
				else if (type == PacketType::ServerAccept)
				{
					ServerAcceptPayload accept{};
					std::memcpy(&accept, packet->payload.data(), sizeof(accept));
					client_id = accept.client_id;
					joined = true;
				}
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
		std::uint32_t sequence = 0;
		while (running.load() && joined)
		{
			reliability.ProcessRetransmits();
			ClientInputPayload input{};
			input.input_sequence = ++sequence;
			input.client_timestamp_ms = static_cast<std::uint32_t>(clock.NowMs());
			input.move_x = direction(rng);
			input.move_y = direction(rng);
			input.attack = action(rng) == 0 ? 1 : 0;
			input.dash = action(rng) == 1 ? 1 : 0;
			SendPacket(socket, server, PacketType::ClientInput, client_id, sequence,
			           reinterpret_cast<const std::uint8_t*>(&input), sizeof(input), reliability);
			++stats.packets_sent;
			SocketAddress source;
			const ssize_t bytes = socket.RecvFrom(buffer.data(), buffer.size(), source);
			if (bytes > 0)
			{
				++stats.packets_received;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(16));
		}
	}

}

int main(int argc, char** argv)
{
	if (argc < 4)
	{
		std::cerr << "usage: load_bot <host> <port> <bot_count>\n";
		return 1;
	}
	const std::string host = argv[1];
	const std::uint16_t port = static_cast<std::uint16_t>(std::stoul(argv[2]));
	const int bot_count = std::stoi(argv[3]);
	BotStats stats;
	std::atomic<bool> running{true};
	std::vector<std::thread> threads;
	threads.reserve(static_cast<std::size_t>(bot_count));
	for (int i = 0; i < bot_count; ++i)
	{
		threads.emplace_back(RunBot, host, port, i, std::ref(stats), std::ref(running));
	}
	std::this_thread::sleep_for(std::chrono::seconds(10));
	running.store(false);
	for (std::thread& thread : threads)
	{
		if (thread.joinable())
		{
			thread.join();
		}
	}
	const std::uint64_t sent = stats.packets_sent.load();
	const std::uint64_t received = stats.packets_received.load();
	std::cout << "bots=" << bot_count << '\n'
	          << "packets_sent=" << sent << '\n'
	          << "packets_received=" << received << '\n'
	          << "packets_lost=" << (sent > received ? sent - received : 0ULL) << '\n';
	return 0;
}
