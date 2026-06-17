#pragma once

#include "Core/IEventLoop.hpp"
#include "Core/ISignalHandler.hpp"

#include <memory>

#ifdef __APPLE__
#include "Core/Mac/EventLoop.hpp"
#include "Core/Mac/SignalHandler.hpp"
#else
#include "Core/Linux/EventLoop.hpp"
#include "Core/Linux/SignalHandler.hpp"
#endif

namespace Arena::Core
{

#ifdef __APPLE__
	using EventLoop = Mac::EventLoop;
	using SignalHandler = Mac::SignalHandler;
#else
	using EventLoop = Linux::EventLoop;
	using SignalHandler = Linux::SignalHandler;
#endif

	std::unique_ptr<IEventLoop> CreateEventLoop();
	std::unique_ptr<ISignalHandler> CreateSignalHandler();

}
