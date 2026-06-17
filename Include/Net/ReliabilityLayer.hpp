#pragma once

#include "Net/Packet.hpp"

#include <array>
#include <cstdint>
#include <functional>

namespace Arena::Core
{
	class IClock;
}

namespace Arena::Net
{
	struct PendingReliablePacket
	{
		bool active;
		std::uint32_t sequence;
		std::uint64_t last_send_ms;
		std::uint8_t retries;
		std::array<std::uint8_t, kMaxPacketSize> data;
		std::size_t size;
	};

	class ReliabilityLayer
	{
	public:
		using SendCallback = std::function<void(const std::uint8_t*, std::size_t)>;

		ReliabilityLayer();
	public:
		void SetSendCallback(SendCallback callback);
		void SetClock(Core::IClock* clock);
		void Reset();

		std::uint32_t NextSendSequence();
		bool OnReceive(const PacketHeader& header, const std::uint8_t* payload, std::size_t payload_size);
		void SendReliable(PacketType type, std::uint32_t client_id, std::uint32_t tick, const std::uint8_t* payload,
		                  std::size_t payload_size);
		void ProcessRetransmits();
		std::uint32_t GetAckToSend() const;
		std::uint32_t GetSendSequence() const;
	private:
		static constexpr std::size_t kPendingCapacity = 16;
		static constexpr std::uint32_t kRetransmitTimeoutMs = 200;
		static constexpr std::uint8_t kMaxRetries = 3;

		void StorePending(std::uint32_t sequence, const std::uint8_t* data, std::size_t size);
		void RemovePending(std::uint32_t sequence);
		void SendStored(const PendingReliablePacket& packet);
	private:
		SendCallback _send_callback;
		Core::IClock* _clock;
		std::uint32_t _send_sequence;
		std::uint32_t _recv_sequence;
		std::uint32_t _ack_to_send;
		std::array<PendingReliablePacket, kPendingCapacity> _pending;
	};

}
