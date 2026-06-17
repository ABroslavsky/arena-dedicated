#pragma once

#include "Core/ILogger.hpp"

#include <mutex>
#include <ostream>

namespace Arena::Core
{
	class Logger : public ILogger
	{
	public:
		explicit Logger(std::ostream& stream);
	public:
		void Log(LogLevel level, std::string_view message) override;
		void SetLevel(LogLevel level) override;
		LogLevel GetLevel() const override;
	private:
		static const char* LevelToString(LogLevel level);
	private:
		std::ostream& _stream;
		LogLevel _level;
		mutable std::mutex _mutex;
	};

	LogLevel ParseLogLevel(std::string_view text);
}
