#include "Net/ReliabilityLayer.hpp"

#include "Core/IClock.hpp"
#include "Net/ProtocolCodec.hpp"

#include <algorithm>
#include <cstring>

namespace Arena::Net
{
	ReliabilityLayer::ReliabilityLayer()
	: _send_callback()
	, _clock(nullptr)
	, _send_sequence(1)
	, _recv_sequence(0)
	, _ack_to_send(0)
	{
		for (auto& entry : _pending)
		{
			entry.active = false;
			entry.sequence = 0;
			entry.last_send_ms = 0;
			entry.retries = 0;
			entry.size = 0;
		}
	}

	void ReliabilityLayer::SetSendCallback(SendCallback callback)
	{
		_send_callback = std::move(callback);
	}

	void ReliabilityLayer::SetClock(Core::IClock* clock)
	{
		_clock = clock;
	}

	void ReliabilityLayer::Reset()
	{
		_send_sequence = 1;
		_recv_sequence = 0;
		_ack_to_send = 0;
		for (auto& entry : _pending)
		{
			entry.active = false;
		}
	}

	std::uint32_t ReliabilityLayer::NextSendSequence()
	{
		return _send_sequence++;
	}

	bool ReliabilityLayer::OnReceive(const PacketHeader& header, const std::uint8_t* payload, std::size_t payload_size)
	{
		if (static_cast<PacketType>(header.type) == PacketType::ReliableAck)
		{
			if (payload_size >= sizeof(ReliableAckPayload))
			{
				ReliableAckPayload ack_payload{};
				std::memcpy(&ack_payload, payload, sizeof(ack_payload));
				RemovePending(ack_payload.ack_sequence);
			}
			return true;
		}
		if ((header.flags & PacketFlags::Reliable) == 0)
		{
			return true;
		}
		if (header.sequence <= _recv_sequence)
		{
			return false;
		}
		_recv_sequence = header.sequence;
		_ack_to_send = header.sequence;
		if (header.ack > 0)
		{
			RemovePending(header.ack);
		}
		return true;
	}

	void ReliabilityLayer::SendReliable(PacketType type, std::uint32_t client_id, std::uint32_t tick,
	                                    const std::uint8_t* payload, std::size_t payload_size)
	{
		if (_send_callback == nullptr)
		{
			return;
		}
		const std::uint32_t sequence = NextSendSequence();
		PacketHeader header = ProtocolCodec::MakeHeader(type, client_id, tick, static_cast<std::uint16_t>(payload_size),
		                                                sequence, _ack_to_send);
		std::array<std::uint8_t, kMaxPacketSize> buffer{};
		const std::size_t size = ProtocolCodec::Encode(header, std::span<const std::uint8_t>(payload, payload_size),
		                                               buffer.data(), buffer.size());
		if (size == 0)
		{
			return;
		}
		StorePending(sequence, buffer.data(), size);
		_send_callback(buffer.data(), size);
	}

	void ReliabilityLayer::ProcessRetransmits()
	{
		if (_clock == nullptr || _send_callback == nullptr)
		{
			return;
		}
		const std::uint64_t now_ms = _clock->NowMs();
		for (auto& entry : _pending)
		{
			if (!entry.active)
			{
				continue;
			}
			if (now_ms - entry.last_send_ms < kRetransmitTimeoutMs)
			{
				continue;
			}
			if (entry.retries >= kMaxRetries)
			{
				entry.active = false;
				continue;
			}
			++entry.retries;
			entry.last_send_ms = now_ms;
			SendStored(entry);
		}
	}

	std::uint32_t ReliabilityLayer::GetAckToSend() const
	{
		return _ack_to_send;
	}

	std::uint32_t ReliabilityLayer::GetSendSequence() const
	{
		return _send_sequence;
	}

	void ReliabilityLayer::StorePending(std::uint32_t sequence, const std::uint8_t* data, std::size_t size)
	{
		for (auto& entry : _pending)
		{
			if (!entry.active)
			{
				entry.active = true;
				entry.sequence = sequence;
				entry.retries = 0;
				entry.size = size;
				if (_clock != nullptr)
				{
					entry.last_send_ms = _clock->NowMs();
				}
				std::memcpy(entry.data.data(), data, size);
				return;
			}
		}
	}

	void ReliabilityLayer::RemovePending(std::uint32_t sequence)
	{
		for (auto& entry : _pending)
		{
			if (entry.active && entry.sequence == sequence)
			{
				entry.active = false;
				return;
			}
		}
		for (auto& entry : _pending)
		{
			if (entry.active && entry.sequence <= sequence)
			{
				entry.active = false;
			}
		}
	}

	void ReliabilityLayer::SendStored(const PendingReliablePacket& packet)
	{
		if (_send_callback != nullptr && packet.size > 0)
		{
			_send_callback(packet.data.data(), packet.size);
		}
	}
}
