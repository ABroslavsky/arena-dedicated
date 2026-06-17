#pragma once

#include "Core/ISignalHandler.hpp"

#include <array>
#include <atomic>
#include <csignal>

namespace Arena::Core::Mac
{
	class SignalHandler : public ISignalHandler
	{
	public:
		SignalHandler();
		~SignalHandler() override;
	public:
		bool Init() override;
		int Fd() const override;
		void Process() override;
		bool IsShutdownRequested() const override;
		bool IsReloadRequested() const override;
		void ClearReloadRequest() override;
	private:
		static void HandleSignal(int signal);
	private:
		std::array<int, 2> _pipe_fds;
		std::atomic<bool> _shutdown_requested;
		std::atomic<bool> _reload_requested;
	};

}
