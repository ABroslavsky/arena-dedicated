#pragma once

#include "Game/Player.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace Arena::Game
{
	class SpatialGrid
	{
	public:
		void Reset();
		void Insert(std::uint32_t player_index, float x, float y);
		void QueryNearby(float x, float y, float radius, std::vector<std::uint32_t>& out_indices) const;
	private:
		static constexpr std::size_t kCellSize = 64;
		static constexpr std::size_t kGridWidth = 16;
		static constexpr std::size_t kGridHeight = 16;
		static constexpr std::size_t kCellCount = kGridWidth * kGridHeight;

		std::size_t CellIndex(float x, float y) const;
	private:
		std::array<std::vector<std::uint32_t>, kCellCount> _cells;
	};
}
