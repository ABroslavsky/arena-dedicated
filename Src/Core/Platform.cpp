#include "Core/Platform.hpp"

namespace Arena::Core
{
	std::unique_ptr<IEventLoop> CreateEventLoop()
	{
		return std::make_unique<EventLoop>();
	}

	std::unique_ptr<ISignalHandler> CreateSignalHandler()
	{
		return std::make_unique<SignalHandler>();
	}
}
