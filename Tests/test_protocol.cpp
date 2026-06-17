#include "Net/Packet.hpp"
#include "Net/ProtocolCodec.hpp"

#include <cassert>
#include <cstring>
#include <iostream>

using namespace Arena::Net;

int main()
{
	PacketHeader header = ProtocolCodec::MakeHeader(PacketType::ClientHello, 7, 42, 4, 9, 3);
	std::array<std::uint8_t, kMaxPacketSize> buffer{};
	const std::size_t header_size = ProtocolCodec::EncodeHeader(header, buffer.data(), buffer.size());
	assert(header_size == kPacketHeaderSize);
	const auto decoded = ProtocolCodec::DecodeHeader(std::span<const std::uint8_t>(buffer.data(), header_size));
	assert(decoded.has_value());
	assert(decoded->magic == kPacketMagic);
	assert(decoded->version == kPacketVersion);
	assert(decoded->client_id == 7);
	assert(decoded->tick == 42);
	header.magic = 0;
	const std::size_t bad_size = ProtocolCodec::EncodeHeader(header, buffer.data(), buffer.size());
	assert(bad_size == kPacketHeaderSize);
	const auto bad_magic = ProtocolCodec::DecodeHeader(std::span<const std::uint8_t>(buffer.data(), bad_size));
	assert(!bad_magic.has_value());
	PacketHeader oversize = ProtocolCodec::MakeHeader(PacketType::ClientInput, 1, 1, kMaxPayloadSize + 1, 1, 0);
	const std::size_t oversize_size = ProtocolCodec::EncodeHeader(oversize, buffer.data(), buffer.size());
	const auto bad_payload = ProtocolCodec::DecodeHeader(std::span<const std::uint8_t>(buffer.data(), oversize_size));
	assert(!bad_payload.has_value());
	std::cout << "test_protocol passed\n";
	return 0;
}
