#pragma once

#include <cstdint>
#include <functional>

namespace Arena::Core
{
	class IEventLoop
	{
	public:
		using EventHandler = std::function<void(std::uint32_t events)>;

		virtual ~IEventLoop() = default;

		virtual bool Register(int fd, std::uint32_t events, EventHandler handler) = 0;
		virtual void Unregister(int fd) = 0;
		virtual bool RegisterTick(std::uint32_t tick_rate_hz, EventHandler handler) = 0;
		virtual void RunOnce(int timeout_ms) = 0;
		virtual void Stop() = 0;
	};
}
