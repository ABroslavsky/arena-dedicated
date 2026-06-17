#include "Core/Mac/EventLoop.hpp"

#include "Core/EventFlags.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <sys/event.h>
#include <sys/time.h>
#include <unistd.h>

namespace Arena::Core::Mac
{
	namespace
	{

		std::int16_t ToKqueueFilter(std::uint32_t events)
		{
			if ((events & PollEvent::Write) != 0)
			{
				return EVFILT_WRITE;
			}
			return EVFILT_READ;
		}

	}

	EventLoop::EventLoop()
	: _kqueue_fd(-1)
	, _running(false)
	, _tick_registered(false)
	, _tick_rate_hz(0)
	, _tick_handler()
	, _registrations()
	{
		_kqueue_fd = kqueue();
	}

	EventLoop::~EventLoop()
	{
		if (_kqueue_fd >= 0)
		{
			close(_kqueue_fd);
		}
	}

	bool EventLoop::UpdateFdRegistration(int fd, std::uint32_t events, bool add)
	{
		if (_kqueue_fd < 0)
		{
			return false;
		}
		struct kevent change{};
		change.ident = static_cast<uintptr_t>(fd);
		change.filter = ToKqueueFilter(events);
		change.flags = add ? EV_ADD | EV_CLEAR : EV_DELETE;
		change.udata = nullptr;
		return ::kevent(_kqueue_fd, &change, 1, nullptr, 0, nullptr) == 0;
	}

	bool EventLoop::UpdateTickRegistration(std::uint32_t tick_rate_hz)
	{
		if (_kqueue_fd < 0 || tick_rate_hz == 0)
		{
			return false;
		}
		struct kevent change{};
		change.ident = kTickIdent;
		change.filter = EVFILT_TIMER;
		change.flags = EV_ADD | EV_CLEAR;
		change.fflags = 0;
		change.data = static_cast<int64_t>(1000 / tick_rate_hz);
		if (change.data <= 0)
		{
			change.data = 1;
		}
		change.udata = nullptr;
		return ::kevent(_kqueue_fd, &change, 1, nullptr, 0, nullptr) == 0;
	}

	bool EventLoop::Register(int fd, std::uint32_t events, EventHandler handler)
	{
		if (!UpdateFdRegistration(fd, events, true))
		{
			return false;
		}
		_registrations.push_back(FdRegistration{fd, events, std::move(handler)});
		return true;
	}

	void EventLoop::Unregister(int fd)
	{
		for (const FdRegistration& registration : _registrations)
		{
			if (registration.fd == fd)
			{
				UpdateFdRegistration(fd, registration.events, false);
				break;
			}
		}
		_registrations.erase(std::remove_if(_registrations.begin(), _registrations.end(),
		                                    [fd](const FdRegistration& entry){ return entry.fd == fd; }),
		                     _registrations.end());
	}

	bool EventLoop::RegisterTick(std::uint32_t tick_rate_hz, EventHandler handler)
	{
		_tick_rate_hz = tick_rate_hz;
		_tick_handler = std::move(handler);
		if (_tick_registered)
		{
			return UpdateTickRegistration(tick_rate_hz);
		}
		if (!UpdateTickRegistration(tick_rate_hz))
		{
			return false;
		}
		_tick_registered = true;
		return true;
	}

	void EventLoop::RunOnce(int timeout_ms)
	{
		if (_kqueue_fd < 0)
		{
			return;
		}
		_running = true;
		timespec timeout{};
		timespec* timeout_ptr = nullptr;
		if (timeout_ms >= 0)
		{
			timeout.tv_sec = timeout_ms / 1000;
			timeout.tv_nsec = static_cast<long>(timeout_ms % 1000) * 1000000L;
			timeout_ptr = &timeout;
		}
		std::array<struct kevent, 64> events{};
		const int ready = ::kevent(_kqueue_fd, nullptr, 0, events.data(), static_cast<int>(events.size()), timeout_ptr);
		if (ready < 0)
		{
			return;
		}
		for (int i = 0; i < ready; ++i)
		{
			const struct kevent& event = events[static_cast<std::size_t>(i)];
			if (event.filter == EVFILT_TIMER && event.ident == kTickIdent)
			{
				if (_tick_handler)
				{
					const int64_t count = event.data > 0 ? event.data : 1;
					for (int64_t i = 0; i < count; ++i)
					{
						_tick_handler(PollEvent::Read);
					}
				}
				continue;
			}
			const int fd = static_cast<int>(event.ident);
			for (const FdRegistration& registration : _registrations)
			{
				if (registration.fd == fd)
				{
					registration.handler(PollEvent::Read);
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
