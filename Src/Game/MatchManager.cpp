#include "Game/MatchManager.hpp"

#include "Core/Config.hpp"

namespace Arena::Game
{
	MatchManager::MatchManager(const Core::Config& config)
	: _max_players_per_match(config.max_players_per_match)
	, _next_match_id(1)
	, _tick_duration(config.tick_rate > 0 ? 1.0f / static_cast<float>(config.tick_rate) : 1.0f / 60.0f)
	, _pool()
	{}

	Match* MatchManager::FindOrCreateMatch()
	{
		Match* selected = nullptr;
		_pool.ForEachActive([&](Match& match, std::uint32_t)
		                    {
			if (selected == nullptr && match.PlayerCount() < _max_players_per_match)
			{
				selected = &match;
			}
		});
		if (selected != nullptr)
		{
			return selected;
		}
		return _pool.Allocate(_next_match_id++, _tick_duration);
	}

	Match* MatchManager::FindMatch(std::uint32_t match_id)
	{
		Match* found = nullptr;
		_pool.ForEachActive([&](Match& match, std::uint32_t)
		                    {
			if (match.GetId() == match_id)
			{
				found = &match;
			}
		});
		return found;
	}

	const Match* MatchManager::FindMatch(std::uint32_t match_id) const
	{
		const Match* found = nullptr;
		const_cast<MatchManager*>(this)->_pool.ForEachActive([&](Match& match, std::uint32_t)
		                                                     {
			if (match.GetId() == match_id)
			{
				found = &match;
			}
		});
		return found;
	}

	bool MatchManager::RemovePlayerFromMatch(std::uint32_t match_id, std::uint32_t client_id)
	{
		Match* match = FindMatch(match_id);
		if (match == nullptr)
		{
			return false;
		}
		const bool removed = match->RemovePlayer(client_id);
		if (match->PlayerCount() == 0)
		{
			_pool.Free(match);
		}
		return removed;
	}

	void MatchManager::CleanupEmptyMatches()
	{
		std::vector<Match*> empty_matches;
		_pool.ForEachActive([&](Match& match, std::uint32_t)
		                    {
			if (match.PlayerCount() == 0)
			{
				empty_matches.push_back(&match);
			}
		});
		for (Match* match : empty_matches)
		{
			_pool.Free(match);
		}
	}

	std::vector<std::uint32_t> MatchManager::GetActiveMatchIds() const
	{
		std::vector<std::uint32_t> ids;
		const_cast<MatchManager*>(this)->_pool.ForEachActive(
		    [&](Match& match, std::uint32_t){ ids.push_back(match.GetId()); });
		return ids;
	}

	std::size_t MatchManager::ActiveMatchCount() const
	{
		return _pool.Used();
	}
}
