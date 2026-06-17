#pragma once

#include "Net/Packet.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace Arena::Net
{
	struct DecodedPacket
	{
		PacketHeader header;
		std::array<std::uint8_t, kMaxPayloadSize> payload{};
	};

	class ProtocolCodec
	{
	public:
		static std::size_t EncodeHeader(const PacketHeader& header, std::uint8_t* buffer, std::size_t buffer_size);
		static std::optional<PacketHeader> DecodeHeader(std::span<const std::uint8_t> buffer);
		static std::size_t Encode(const PacketHeader& header, std::span<const std::uint8_t> payload,
		                          std::uint8_t* buffer, std::size_t buffer_size);
		static std::optional<DecodedPacket> Decode(std::span<const std::uint8_t> buffer);
		static PacketHeader MakeHeader(PacketType type, std::uint32_t client_id, std::uint32_t tick,
		                               std::uint16_t payload_size, std::uint32_t sequence, std::uint32_t ack);
	};
}
