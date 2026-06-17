#pragma once

namespace Arena::Core
{
	class ISignalHandler
	{
	public:
		virtual ~ISignalHandler() = default;

		virtual bool Init() = 0;
		virtual int Fd() const = 0;
		virtual void Process() = 0;
		virtual bool IsShutdownRequested() const = 0;
		virtual bool IsReloadRequested() const = 0;
		virtual void ClearReloadRequest() = 0;
	};
}
