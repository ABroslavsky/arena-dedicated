#pragma once

#include <string>
#include <string_view>

namespace Arena::Core
{
	enum class LogLevel
	{
		Debug,
		Info,
		Warn,
		Error
	};

	class ILogger
	{
	public:
		virtual ~ILogger() = default;

		virtual void Log(LogLevel level, std::string_view message) = 0;
		virtual void SetLevel(LogLevel level) = 0;
		virtual LogLevel GetLevel() const = 0;
	};
}
