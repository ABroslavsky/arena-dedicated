#pragma once

#include "Core/ISignalHandler.hpp"

#include <atomic>
#include <csignal>

namespace Arena::Core::Linux
{
	class SignalHandler : public ISignalHandler
	{
	public:
		SignalHandler();
	public:
		bool Init() override;
		int Fd() const override;
		void Process() override;
		bool IsShutdownRequested() const override;
		bool IsReloadRequested() const override;
		void ClearReloadRequest() override;

	private:
		int _signal_fd;
		std::atomic<bool> _shutdown_requested;
		std::atomic<bool> _reload_requested;
	};

}
