#include "Security/RateLimiter.hpp"

namespace Arena::Security
{
	RateLimiter::RateLimiter()
	: _max_per_second(0)
	, _window_start_ms(0)
	, _count_in_window(0)
	, _violation_count(0)
	{}

	RateLimiter::RateLimiter(std::uint32_t max_per_second)
	: _max_per_second(max_per_second)
	, _window_start_ms(0)
	, _count_in_window(0)
	, _violation_count(0)
	{}

	void RateLimiter::Reset()
	{
		_window_start_ms = 0;
		_count_in_window = 0;
		_violation_count = 0;
	}

	bool RateLimiter::Allow(std::uint64_t now_ms)
	{
		if (_window_start_ms == 0 || now_ms - _window_start_ms >= 1000)
		{
			_window_start_ms = now_ms;
			_count_in_window = 0;
		}
		if (_count_in_window >= _max_per_second)
		{
			++_violation_count;
			return false;
		}
		++_count_in_window;
		return true;
	}

	std::uint32_t RateLimiter::ViolationCount() const
	{
		return _violation_count;
	}
}
