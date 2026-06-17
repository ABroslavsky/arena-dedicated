#include "Core/Time.hpp"

#include <ctime>

namespace Arena::Core
{
	std::uint64_t Time::NowMs() const
	{
		timespec ts{};
		clock_gettime(CLOCK_MONOTONIC, &ts);
		return static_cast<std::uint64_t>(ts.tv_sec) * 1000ULL + static_cast<std::uint64_t>(ts.tv_nsec / 1000000ULL);
	}

	std::uint64_t Time::NowUs() const
	{
		timespec ts{};
		clock_gettime(CLOCK_MONOTONIC, &ts);
		return static_cast<std::uint64_t>(ts.tv_sec) * 1000000ULL + static_cast<std::uint64_t>(ts.tv_nsec / 1000ULL);
	}
}
