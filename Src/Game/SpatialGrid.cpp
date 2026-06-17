#include "Game/SpatialGrid.hpp"

#include <cmath>

namespace Arena::Game
{
	void SpatialGrid::Reset()
	{
		for (auto& cell : _cells)
		{
			cell.clear();
		}
	}

	void SpatialGrid::Insert(std::uint32_t player_index, float x, float y)
	{
		const std::size_t index = CellIndex(x, y);
		_cells[index].push_back(player_index);
	}

	void SpatialGrid::QueryNearby(float x, float y, float radius, std::vector<std::uint32_t>& out_indices) const
	{
		const int min_cell_x = static_cast<int>((x - radius) / static_cast<float>(kCellSize));
		const int min_cell_y = static_cast<int>((y - radius) / static_cast<float>(kCellSize));
		const int max_cell_x = static_cast<int>((x + radius) / static_cast<float>(kCellSize));
		const int max_cell_y = static_cast<int>((y + radius) / static_cast<float>(kCellSize));
		for (int cell_y = min_cell_y; cell_y <= max_cell_y; ++cell_y)
		{
			for (int cell_x = min_cell_x; cell_x <= max_cell_x; ++cell_x)
			{
				if (cell_x < 0 || cell_y < 0 || cell_x >= static_cast<int>(kGridWidth) ||
				    cell_y >= static_cast<int>(kGridHeight))
				{
					continue;
				}
				const std::size_t index = static_cast<std::size_t>(cell_y * static_cast<int>(kGridWidth) + cell_x);
				for (const std::uint32_t player_index : _cells[index])
				{
					out_indices.push_back(player_index);
				}
			}
		}
	}

	std::size_t SpatialGrid::CellIndex(float x, float y) const
	{
		const std::size_t cell_x = std::min<std::size_t>(
		    kGridWidth - 1, static_cast<std::size_t>(std::max(0.0f, x) / static_cast<float>(kCellSize)));
		const std::size_t cell_y = std::min<std::size_t>(
		    kGridHeight - 1, static_cast<std::size_t>(std::max(0.0f, y) / static_cast<float>(kCellSize)));
		return cell_y * kGridWidth + cell_x;
	}
}
