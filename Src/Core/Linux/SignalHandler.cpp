#include "Core/Linux/SignalHandler.hpp"

#include <sys/signalfd.h>
#include <unistd.h>

namespace Arena::Core::Linux
{
	SignalHandler::SignalHandler()
	: _signal_fd(-1)
	, _shutdown_requested(false)
	, _reload_requested(false)
	{}

	bool SignalHandler::Init()
	{
		sigset_t mask{};
		sigemptyset(&mask);
		sigaddset(&mask, SIGINT);
		sigaddset(&mask, SIGTERM);
		sigaddset(&mask, SIGHUP);
		if (sigprocmask(SIG_BLOCK, &mask, nullptr) != 0)
		{
			return false;
		}
		_signal_fd = signalfd(-1, &mask, SFD_NONBLOCK | SFD_CLOEXEC);
		return _signal_fd >= 0;
	}

	int SignalHandler::Fd() const
	{
		return _signal_fd;
	}

	void SignalHandler::Process()
	{
		if (_signal_fd < 0)
		{
			return;
		}
		signalfd_siginfo info{};
		const ssize_t bytes = read(_signal_fd, &info, sizeof(info));
		if (bytes != static_cast<ssize_t>(sizeof(info)))
		{
			return;
		}
		if (info.ssi_signo == SIGINT || info.ssi_signo == SIGTERM)
		{
			_shutdown_requested.store(true);
		}
		else if (info.ssi_signo == SIGHUP)
		{
			_reload_requested.store(true);
		}
	}

	bool SignalHandler::IsShutdownRequested() const
	{
		return _shutdown_requested.load();
	}

	bool SignalHandler::IsReloadRequested() const
	{
		return _reload_requested.load();
	}

	void SignalHandler::ClearReloadRequest()
	{
		_reload_requested.store(false);
	}

}
