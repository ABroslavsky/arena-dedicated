#pragma once

#include "Core/IClock.hpp"

namespace Arena::Core
{
	class Time : public IClock
	{
	public:
		std::uint64_t NowMs() const override;
		std::uint64_t NowUs() const override;
	};
}
