#pragma once

#include <cstdint>

namespace Arena::Security
{
	class RateLimiter
	{
	public:
		RateLimiter();
		explicit RateLimiter(std::uint32_t max_per_second);
	public:
		void Reset();
		bool Allow(std::uint64_t now_ms);
		std::uint32_t ViolationCount() const;

	private:
		std::uint32_t _max_per_second;
		std::uint64_t _window_start_ms;
		std::uint32_t _count_in_window;
		std::uint32_t _violation_count;
	};
}
