#pragma once

#include "Core/IEventLoop.hpp"

#include <cstdint>
#include <functional>
#include <vector>

namespace Arena::Core::Mac
{
	class EventLoop : public IEventLoop
	{
	public:
		EventLoop();
		~EventLoop() override;

		EventLoop(const EventLoop&) = delete;
		EventLoop& operator=(const EventLoop&) = delete;
	public:
		bool Register(int fd, std::uint32_t events, EventHandler handler) override;
		void Unregister(int fd) override;
		bool RegisterTick(std::uint32_t tick_rate_hz, EventHandler handler) override;
		void RunOnce(int timeout_ms) override;
		void Stop() override;
	private:
		static constexpr uintptr_t kTickIdent = 1;

		struct FdRegistration
		{
			int fd;
			std::uint32_t events;
			EventHandler handler;
		};

		bool UpdateFdRegistration(int fd, std::uint32_t events, bool add);
		bool UpdateTickRegistration(std::uint32_t tick_rate_hz);
	private:
		int _kqueue_fd;
		bool _running;
		bool _tick_registered;
		std::uint32_t _tick_rate_hz;
		EventHandler _tick_handler;
		std::vector<FdRegistration> _registrations;
	};

}
