#pragma once

#include "Game/Match.hpp"
#include "Memory/ObjectPool.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace Arena::Core
{
	struct Config;
}

namespace Arena::Game
{
	class MatchManager
	{
	public:
		explicit MatchManager(const Core::Config& config);
	public:
		Match* FindOrCreateMatch();
		Match* FindMatch(std::uint32_t match_id);
		const Match* FindMatch(std::uint32_t match_id) const;
		bool RemovePlayerFromMatch(std::uint32_t match_id, std::uint32_t client_id);
		void CleanupEmptyMatches();
		std::vector<std::uint32_t> GetActiveMatchIds() const;
		std::size_t ActiveMatchCount() const;
	private:
		using MatchPool = Memory::ObjectPool<Match, 64>;
	private:
		std::uint32_t _max_players_per_match;
		std::uint32_t _next_match_id;
		float _tick_duration;
		MatchPool _pool;
	};

}
