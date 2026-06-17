#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace Arena::Net
{
	constexpr std::uint32_t kPacketMagic = 0x41524E41U;
	constexpr std::uint8_t kPacketVersion = 1;
	constexpr std::size_t kMaxPacketSize = 2048;
	constexpr std::size_t kMaxPayloadSize = 1400;
	constexpr std::size_t kPacketHeaderSize = 26;
	constexpr std::size_t kMaxNicknameLength = 32;

	enum class PacketType : std::uint8_t
	{
		ClientHello = 1,
		ServerChallenge = 2,
		ClientJoin = 3,
		ServerAccept = 4,
		ClientInput = 5,
		ServerSnapshot = 6,
		ClientPing = 7,
		ServerPong = 8,
		ClientDisconnect = 9,
		ServerError = 10,
		ReliableAck = 11
	};

	enum PacketFlags : std::uint16_t
	{
		Reliable = 1 << 0
	};

	struct PacketHeader
	{
		std::uint32_t magic;
		std::uint8_t version;
		std::uint8_t type;
		std::uint16_t flags;
		std::uint32_t sequence;
		std::uint32_t ack;
		std::uint32_t client_id;
		std::uint32_t tick;
		std::uint16_t payload_size;
	};

	struct ClientHelloPayload
	{
		std::uint32_t protocol_version;
	};

	struct ServerChallengePayload
	{
		std::uint32_t challenge;
		std::uint32_t server_time_ms;
	};

	struct ClientJoinPayload
	{
		char nickname[kMaxNicknameLength];
	};

	struct ServerAcceptPayload
	{
		std::uint32_t client_id;
		std::uint32_t match_id;
		std::uint32_t tick;
	};

	struct ClientInputPayload
	{
		std::uint32_t input_sequence;
		std::uint32_t client_timestamp_ms;
		float move_x;
		float move_y;
		std::uint8_t attack;
		std::uint8_t dash;
		std::uint8_t reserved[2];
	};

	struct PlayerSnapshot
	{
		std::uint32_t client_id;
		float x;
		float y;
		std::int16_t hp;
		std::uint8_t alive;
		std::uint8_t reserved;
	};

	struct ServerSnapshotPayload
	{
		std::uint32_t match_id;
		std::uint32_t tick;
		std::uint16_t player_count;
		std::uint16_t reserved;
	};

	struct ClientPingPayload
	{
		std::uint32_t client_timestamp_ms;
	};

	struct ServerPongPayload
	{
		std::uint32_t client_timestamp_ms;
		std::uint32_t server_timestamp_ms;
	};

	struct ServerErrorPayload
	{
		std::uint32_t error_code;
		char message[64];
	};

	struct ReliableAckPayload
	{
		std::uint32_t ack_sequence;
	};

	bool IsReliablePacket(PacketType type);
}
