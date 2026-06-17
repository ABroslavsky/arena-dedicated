#include "Core/Logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace Arena::Core
{
	Logger::Logger(std::ostream& stream)
	: _stream(stream)
	, _level(LogLevel::Info)
	{}

	void Logger::Log(LogLevel level, std::string_view message)
	{
		if (static_cast<int>(level) < static_cast<int>(_level))
		{
			return;
		}
		const auto now = std::chrono::system_clock::now();
		const std::time_t time_value = std::chrono::system_clock::to_time_t(now);
		std::tm local_time{};
		localtime_r(&time_value, &local_time);
		std::ostringstream formatted;
		formatted << '[' << std::put_time(&local_time, "%Y-%m-%d %H:%M:%S") << "] [" << LevelToString(level) << "] "
		          << message;
		std::lock_guard<std::mutex> lock(_mutex);
		_stream << formatted.str() << '\n';
		_stream.flush();
	}

	void Logger::SetLevel(LogLevel level)
	{
		_level = level;
	}

	LogLevel Logger::GetLevel() const
	{
		return _level;
	}

	const char* Logger::LevelToString(LogLevel level)
	{
		switch (level)
		{
		case LogLevel::Debug:
			return "DEBUG";
		case LogLevel::Info:
			return "INFO";
		case LogLevel::Warn:
			return "WARN";
		case LogLevel::Error:
			return "ERROR";
		}
		return "INFO";
	}

	LogLevel ParseLogLevel(std::string_view text)
	{
		if (text == "debug")
		{
			return LogLevel::Debug;
		}
		if (text == "warn")
		{
			return LogLevel::Warn;
		}
		if (text == "error")
		{
			return LogLevel::Error;
		}
		return LogLevel::Info;
	}
}
