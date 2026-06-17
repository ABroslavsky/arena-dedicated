#include "Core/Time.hpp"
#include "Net/ProtocolCodec.hpp"
#include "Net/ReliabilityLayer.hpp"

#include <cassert>
#include <iostream>
#include <vector>

using Arena::Core::Time;
using namespace Arena::Net;

int main()
{
	Time clock;
	std::vector<std::uint8_t> sent;
	ReliabilityLayer layer;
	layer.SetClock(&clock);
	layer.SetSendCallback([&](const std::uint8_t* data, std::size_t size){ sent.assign(data, data + size); });
	const std::uint32_t sequence = layer.NextSendSequence();
	assert(sequence == 1);
	layer.SendReliable(PacketType::ServerAccept, 5, 10, nullptr, 0);
	assert(!sent.empty());
	PacketHeader header{};
	header.magic = kPacketMagic;
	header.version = kPacketVersion;
	header.type = static_cast<std::uint8_t>(PacketType::ServerAccept);
	header.flags = PacketFlags::Reliable;
	header.sequence = 1;
	header.ack = 0;
	header.client_id = 5;
	header.tick = 10;
	header.payload_size = 0;
	assert(layer.OnReceive(header, nullptr, 0));
	header.sequence = 1;
	assert(!layer.OnReceive(header, nullptr, 0));
	ReliableAckPayload ack{};
	ack.ack_sequence = 1;
	PacketHeader ack_header = ProtocolCodec::MakeHeader(PacketType::ReliableAck, 5, 10, sizeof(ack), 2, 0);
	assert(layer.OnReceive(ack_header, reinterpret_cast<const std::uint8_t*>(&ack), sizeof(ack)));
	std::cout << "test_reliability passed\n";
	return 0;
}
