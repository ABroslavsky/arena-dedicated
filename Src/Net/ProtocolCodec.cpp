#include "Net/ProtocolCodec.hpp"

#include <arpa/inet.h>
#include <cstring>

namespace Arena::Net
{
	namespace
	{

		std::uint32_t ReadU32(const std::uint8_t* data)
		{
			std::uint32_t value = 0;
			std::memcpy(&value, data, sizeof(value));
			return ntohl(value);
		}

		std::uint16_t ReadU16(const std::uint8_t* data)
		{
			std::uint16_t value = 0;
			std::memcpy(&value, data, sizeof(value));
			return ntohs(value);
		}

		void WriteU32(std::uint8_t* data, std::uint32_t value)
		{
			const std::uint32_t network = htonl(value);
			std::memcpy(data, &network, sizeof(network));
		}

		void WriteU16(std::uint8_t* data, std::uint16_t value)
		{
			const std::uint16_t network = htons(value);
			std::memcpy(data, &network, sizeof(network));
		}

	}

	std::size_t ProtocolCodec::EncodeHeader(const PacketHeader& header, std::uint8_t* buffer, std::size_t buffer_size)
	{
		if (buffer_size < kPacketHeaderSize)
		{
			return 0;
		}
		WriteU32(buffer + 0, header.magic);
		buffer[4] = header.version;
		buffer[5] = header.type;
		WriteU16(buffer + 6, header.flags);
		WriteU32(buffer + 8, header.sequence);
		WriteU32(buffer + 12, header.ack);
		WriteU32(buffer + 16, header.client_id);
		WriteU32(buffer + 20, header.tick);
		WriteU16(buffer + 24, header.payload_size);
		return kPacketHeaderSize;
	}

	std::optional<PacketHeader> ProtocolCodec::DecodeHeader(std::span<const std::uint8_t> buffer)
	{
		if (buffer.size() < kPacketHeaderSize)
		{
			return std::nullopt;
		}
		PacketHeader header{};
		header.magic = ReadU32(buffer.data() + 0);
		header.version = buffer[4];
		header.type = buffer[5];
		header.flags = ReadU16(buffer.data() + 6);
		header.sequence = ReadU32(buffer.data() + 8);
		header.ack = ReadU32(buffer.data() + 12);
		header.client_id = ReadU32(buffer.data() + 16);
		header.tick = ReadU32(buffer.data() + 20);
		header.payload_size = ReadU16(buffer.data() + 24);
		if (header.magic != kPacketMagic || header.version != kPacketVersion)
		{
			return std::nullopt;
		}
		if (header.payload_size > kMaxPayloadSize)
		{
			return std::nullopt;
		}
		return header;
	}

	std::size_t ProtocolCodec::Encode(const PacketHeader& header, std::span<const std::uint8_t> payload,
	                                  std::uint8_t* buffer, std::size_t buffer_size)
	{
		if (buffer_size < kPacketHeaderSize + payload.size())
		{
			return 0;
		}
		const std::size_t header_size = EncodeHeader(header, buffer, buffer_size);
		if (header_size == 0)
		{
			return 0;
		}
		if (!payload.empty())
		{
			std::memcpy(buffer + header_size, payload.data(), payload.size());
		}
		return header_size + payload.size();
	}

	std::optional<DecodedPacket> ProtocolCodec::Decode(std::span<const std::uint8_t> buffer)
	{
		const auto header = DecodeHeader(buffer);
		if (!header.has_value())
		{
			return std::nullopt;
		}
		if (buffer.size() < kPacketHeaderSize + header->payload_size)
		{
			return std::nullopt;
		}
		DecodedPacket packet{};
		packet.header = header.value();
		if (packet.header.payload_size > 0)
		{
			std::memcpy(packet.payload.data(), buffer.data() + kPacketHeaderSize, packet.header.payload_size);
		}
		return packet;
	}

	PacketHeader ProtocolCodec::MakeHeader(PacketType type, std::uint32_t client_id, std::uint32_t tick,
	                                       std::uint16_t payload_size, std::uint32_t sequence, std::uint32_t ack)
	{
		PacketHeader header{};
		header.magic = kPacketMagic;
		header.version = kPacketVersion;
		header.type = static_cast<std::uint8_t>(type);
		header.flags = IsReliablePacket(type) ? static_cast<std::uint16_t>(PacketFlags::Reliable) : 0;
		header.sequence = sequence;
		header.ack = ack;
		header.client_id = client_id;
		header.tick = tick;
		header.payload_size = payload_size;
		return header;
	}
}
