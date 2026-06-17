#pragma once

#include "Core/IEventLoop.hpp"

#include <cstdint>
#include <functional>
#include <vector>

namespace Arena::Core::Linux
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
		struct FdRegistration
		{
			int fd;
			std::uint32_t events;
			EventHandler handler;
		};
	private:
		int _epoll_fd;
		int _timer_fd;
		bool _running;
		bool _tick_registered;
		EventHandler _tick_handler;
		std::vector<FdRegistration> _registrations;
	};

}
