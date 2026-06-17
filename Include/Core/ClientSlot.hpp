#pragma once

#include "Net/ReliabilityLayer.hpp"
#include "Net/SocketAddress.hpp"
#include "Security/RateLimiter.hpp"

#include <cstdint>
#include <string>

namespace Arena::Core
{
	enum class ClientState : std::uint8_t
	{
		Disconnected,
		HelloReceived,
		Joined
	};

	struct ClientSlot
	{
		bool active;
		std::uint32_t client_id;
		ClientState state;
		std::uint32_t match_id;
		std::uint32_t challenge;
		std::string nickname;
		Net::SocketAddress address;
		std::uint64_t last_seen_ms;
		Net::ReliabilityLayer reliability;
		Security::RateLimiter input_limiter;
	};

}
