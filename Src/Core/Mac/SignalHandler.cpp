#include "Core/Mac/SignalHandler.hpp"

#include <fcntl.h>
#include <unistd.h>

namespace Arena::Core::Mac
{
	namespace
	{

		SignalHandler* g_instance = nullptr;

	}

	SignalHandler::SignalHandler()
	: _pipe_fds{-1, -1}
	, _shutdown_requested(false)
	, _reload_requested(false)
	{
	}

	SignalHandler::~SignalHandler()
	{
		if (g_instance == this)
		{
			g_instance = nullptr;
		}
		if (_pipe_fds[0] >= 0)
		{
			close(_pipe_fds[0]);
		}
		if (_pipe_fds[1] >= 0)
		{
			close(_pipe_fds[1]);
		}
	}

	bool SignalHandler::Init()
	{
		if (pipe(_pipe_fds.data()) != 0)
		{
			return false;
		}
		const int flags = fcntl(_pipe_fds[0], F_GETFL, 0);
		if (flags >= 0)
		{
			fcntl(_pipe_fds[0], F_SETFL, flags | O_NONBLOCK);
		}
		g_instance = this;
		struct sigaction action{};
		action.sa_handler = HandleSignal;
		sigemptyset(&action.sa_mask);
		action.sa_flags = SA_RESTART;
		if (sigaction(SIGINT, &action, nullptr) != 0)
		{
			return false;
		}
		if (sigaction(SIGTERM, &action, nullptr) != 0)
		{
			return false;
		}
		if (sigaction(SIGHUP, &action, nullptr) != 0)
		{
			return false;
		}
		return true;
	}

	int SignalHandler::Fd() const
	{
		return _pipe_fds[0];
	}

	void SignalHandler::Process()
	{
		if (_pipe_fds[0] < 0)
		{
			return;
		}
		std::array<char, 16> buffer{};
		while (read(_pipe_fds[0], buffer.data(), buffer.size()) > 0)
		{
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

	void SignalHandler::HandleSignal(int signal)
	{
		if (g_instance == nullptr)
		{
			return;
		}
		if (signal == SIGINT || signal == SIGTERM)
		{
			g_instance->_shutdown_requested.store(true);
		}
		else if (signal == SIGHUP)
		{
			g_instance->_reload_requested.store(true);
		}
		const char byte = 1;
		if (g_instance->_pipe_fds[1] >= 0)
		{
			write(g_instance->_pipe_fds[1], &byte, 1);
		}
	}

}
