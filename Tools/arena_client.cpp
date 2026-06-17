#include "Core/Time.hpp"
#include "Net/Packet.hpp"
#include "Net/ProtocolCodec.hpp"
#include "Net/ReliabilityLayer.hpp"
#include "Net/SocketAddress.hpp"
#include "Net/UdpSocket.hpp"

#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <string>
#include <sys/select.h>
#include <unistd.h>

using Arena::Core::Time;
using namespace Arena::Net;

namespace
{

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

}

int main(int argc, char** argv)
{
	if (argc < 4)
	{
		std::cerr << "usage: arena_client <host> <port> <nickname>\n";
		return 1;
	}
	const std::string host = argv[1];
	const std::uint16_t port = static_cast<std::uint16_t>(std::stoul(argv[2]));
	const std::string nickname = argv[3];
	UdpSocket socket;
	socket.SetNonBlocking();
	const SocketAddress server = SocketAddress::FromIpv4Port(host, port);
	Time clock;
	ReliabilityLayer reliability;
	reliability.SetClock(&clock);
	reliability.SetSendCallback([&](const std::uint8_t* data, std::size_t size){ socket.SendTo(data, size, server); });
	std::uint32_t client_id = 0;
	std::uint32_t match_id = 0;
	ClientHelloPayload hello{};
	hello.protocol_version = kPacketVersion;
	SendPacket(socket, server, PacketType::ClientHello, 0, 0, reinterpret_cast<const std::uint8_t*>(&hello),
	           sizeof(hello), reliability);
	std::array<std::uint8_t, kMaxPacketSize> buffer{};
	bool joined = false;
	for (int attempt = 0; attempt < 200 && !joined; ++attempt)
	{
		reliability.ProcessRetransmits();
		fd_set readfds;
		FD_ZERO(&readfds);
		FD_SET(socket.Fd(), &readfds);
		timeval timeout{0, 20000};
		select(socket.Fd() + 1, &readfds, nullptr, nullptr, &timeout);
		SocketAddress source;
		const ssize_t bytes = socket.RecvFrom(buffer.data(), buffer.size(), source);
		if (bytes > 0)
		{
			const auto packet =
			    ProtocolCodec::Decode(std::span<const std::uint8_t>(buffer.data(), static_cast<std::size_t>(bytes)));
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
				std::strncpy(join.nickname, nickname.c_str(), sizeof(join.nickname) - 1);
				SendPacket(socket, server, PacketType::ClientJoin, packet->header.client_id, 0,
				           reinterpret_cast<const std::uint8_t*>(&join), sizeof(join), reliability);
			}
			else if (type == PacketType::ServerAccept)
			{
				ServerAcceptPayload accept{};
				std::memcpy(&accept, packet->payload.data(), sizeof(accept));
				client_id = accept.client_id;
				match_id = accept.match_id;
				joined = true;
			}
			else if (type == PacketType::ServerSnapshot)
			{
				ServerSnapshotPayload snapshot_header{};
				std::memcpy(&snapshot_header, packet->payload.data(), sizeof(snapshot_header));
				std::cout << "snapshot tick=" << snapshot_header.tick << " players=" << snapshot_header.player_count
				          << '\n';
				std::size_t offset = sizeof(ServerSnapshotPayload);
				for (std::uint16_t i = 0; i < snapshot_header.player_count; ++i)
				{
					PlayerSnapshot player{};
					std::memcpy(&player, packet->payload.data() + offset, sizeof(player));
					offset += sizeof(player);
					std::cout << "  id=" << player.client_id << " x=" << player.x << " y=" << player.y
					          << " hp=" << player.hp << " alive=" << static_cast<int>(player.alive) << '\n';
				}
			}
		}
		if (!joined && client_id == 0)
		{
			SendPacket(socket, server, PacketType::ClientHello, 0, 0, reinterpret_cast<const std::uint8_t*>(&hello),
			           sizeof(hello), reliability);
		}
	}
	if (!joined)
	{
		std::cerr << "failed to join server\n";
		return 1;
	}
	std::cout << "joined client_id=" << client_id << " match_id=" << match_id << '\n';
	float move_x = 1.0f;
	for (int frame = 0; frame < 300; ++frame)
	{
		ClientInputPayload input{};
		input.input_sequence = static_cast<std::uint32_t>(frame + 1);
		input.client_timestamp_ms = static_cast<std::uint32_t>(clock.NowMs());
		input.move_x = move_x;
		input.move_y = 0.0f;
		input.attack = frame % 60 == 0 ? 1 : 0;
		input.dash = 0;
		SendPacket(socket, server, PacketType::ClientInput, client_id, frame,
		           reinterpret_cast<const std::uint8_t*>(&input), sizeof(input), reliability);
		if (frame % 120 == 0)
		{
			move_x = -move_x;
		}
		fd_set readfds;
		FD_ZERO(&readfds);
		FD_SET(socket.Fd(), &readfds);
		timeval timeout{0, 16000};
		select(socket.Fd() + 1, &readfds, nullptr, nullptr, &timeout);
		SocketAddress source;
		const ssize_t bytes = socket.RecvFrom(buffer.data(), buffer.size(), source);
		if (bytes > 0)
		{
			const auto packet =
			    ProtocolCodec::Decode(std::span<const std::uint8_t>(buffer.data(), static_cast<std::size_t>(bytes)));
			if (!packet.has_value())
			{
				continue;
			}
			if (static_cast<PacketType>(packet->header.type) == PacketType::ServerSnapshot)
			{
				ServerSnapshotPayload snapshot_header{};
				std::memcpy(&snapshot_header, packet->payload.data(), sizeof(snapshot_header));
				std::cout << "tick=" << snapshot_header.tick << " players=" << snapshot_header.player_count << '\n';
			}
		}
	}
	return 0;
}
