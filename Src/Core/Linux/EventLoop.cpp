#include "Core/Linux/EventLoop.hpp"

#include "Core/EventFlags.hpp"

#include <algorithm>
#include <array>
#include <cerrno>
#include <sys/epoll.h>
#include <sys/timerfd.h>
#include <unistd.h>

namespace Arena::Core::Linux
{
	namespace
	{

		std::uint32_t ToEpollEvents(std::uint32_t events)
		{
			std::uint32_t epoll_events = 0;
			if ((events & PollEvent::Read) != 0)
			{
				epoll_events |= EPOLLIN;
			}
			if ((events & PollEvent::Write) != 0)
			{
				epoll_events |= EPOLLOUT;
			}
			return epoll_events;
		}

	}

	EventLoop::EventLoop()
	: _epoll_fd(-1)
	, _timer_fd(-1)
	, _running(false)
	, _tick_registered(false)
	, _tick_handler()
	, _registrations()
	{
		_epoll_fd = epoll_create1(0);
	}

	EventLoop::~EventLoop()
	{
		if (_timer_fd >= 0)
		{
			close(_timer_fd);
		}
		if (_epoll_fd >= 0)
		{
			close(_epoll_fd);
		}
	}

	bool EventLoop::Register(int fd, std::uint32_t events, EventHandler handler)
	{
		if (_epoll_fd < 0)
		{
			return false;
		}
		epoll_event event{};
		event.events = ToEpollEvents(events);
		event.data.fd = fd;
		if (epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &event) != 0)
		{
			return false;
		}
		_registrations.push_back(FdRegistration{fd, events, std::move(handler)});
		return true;
	}

	void EventLoop::Unregister(int fd)
	{
		if (_epoll_fd < 0)
		{
			return;
		}
		epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, fd, nullptr);
		_registrations.erase(std::remove_if(_registrations.begin(), _registrations.end(),
		                                    [fd](const FdRegistration& entry){ return entry.fd == fd; }),
		                     _registrations.end());
	}

	bool EventLoop::RegisterTick(std::uint32_t tick_rate_hz, EventHandler handler)
	{
		if (_epoll_fd < 0 || tick_rate_hz == 0)
		{
			return false;
		}
		if (_timer_fd < 0)
		{
			_timer_fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
			if (_timer_fd < 0)
			{
				return false;
			}
		}
		const std::uint64_t interval_ns = 1000000000ULL / static_cast<std::uint64_t>(tick_rate_hz);
		itimerspec spec{};
		spec.it_interval.tv_sec = static_cast<time_t>(interval_ns / 1000000000ULL);
		spec.it_interval.tv_nsec = static_cast<long>(interval_ns % 1000000000ULL);
		spec.it_value = spec.it_interval;
		if (timerfd_settime(_timer_fd, 0, &spec, nullptr) != 0)
		{
			return false;
		}
		_tick_handler = std::move(handler);
		if (!_tick_registered)
		{
			if (!Register(_timer_fd, PollEvent::Read, [this](std::uint32_t)
			              {
				    if (!_tick_handler)
				    {
					    return;
				    }
				    std::uint64_t expirations = 0;
				    const ssize_t bytes = read(_timer_fd, &expirations, sizeof(expirations));
				    if (bytes != static_cast<ssize_t>(sizeof(expirations)))
				    {
					    return;
				    }
				    for (std::uint64_t i = 0; i < expirations; ++i)
				    {
					    _tick_handler(PollEvent::Read);
				    }
			    }))
			{
				return false;
			}
			_tick_registered = true;
		}
		return true;
	}

	void EventLoop::RunOnce(int timeout_ms)
	{
		if (_epoll_fd < 0)
		{
			return;
		}
		_running = true;
		std::array<epoll_event, 64> events{};
		const int ready = epoll_wait(_epoll_fd, events.data(), static_cast<int>(events.size()), timeout_ms);
		if (ready < 0)
		{
			return;
		}
		for (int i = 0; i < ready; ++i)
		{
			const int fd = events[i].data.fd;
			for (const FdRegistration& registration : _registrations)
			{
				if (registration.fd == fd)
				{
					registration.handler(events[i].events);
					break;
				}
			}
		}
	}

	void EventLoop::Stop()
	{
		_running = false;
	}

}
