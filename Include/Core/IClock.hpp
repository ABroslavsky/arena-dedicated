#pragma once

#include <cstdint>

namespace Arena::Core
{
	class IClock
	{
	public:
		virtual ~IClock() = default;

		virtual std::uint64_t NowMs() const = 0;
		virtual std::uint64_t NowUs() const = 0;
	};
}
