#include "Game/Match.hpp"

namespace Arena::Game
{
	Match::Match(std::uint32_t match_id, float tick_duration)
	: _match_id(match_id)
	, _simulation(tick_duration)
	{}

	std::uint32_t Match::GetId() const
	{
		return _match_id;
	}

	std::size_t Match::PlayerCount() const
	{
		return _simulation.GetWorld().PlayerCount();
	}

	bool Match::HasPlayer(std::uint32_t client_id) const
	{
		return _simulation.GetWorld().FindPlayer(client_id) != nullptr;
	}

	bool Match::AddPlayer(std::uint32_t client_id, std::string nickname)
	{
		if (_simulation.GetWorld().PlayerCount() >= kMaxPlayersPerMatch)
		{
			return false;
		}
		const auto slot = _simulation.GetWorld().AddPlayer(client_id, std::move(nickname));
		if (!slot.has_value())
		{
			return false;
		}
		Player* player = _simulation.GetWorld().FindPlayer(client_id);
		if (player != nullptr)
		{
			player->match_id = _match_id;
		}
		return true;
	}

	bool Match::RemovePlayer(std::uint32_t client_id)
	{
		return _simulation.GetWorld().RemovePlayer(client_id);
	}

	void Match::QueueInput(std::uint32_t client_id, const InputCommand& input)
	{
		_simulation.QueueInput(client_id, input);
	}

	void Match::Tick(std::uint32_t tick)
	{
		_simulation.Tick(tick);
	}

	SimulationSystem& Match::GetSimulation()
	{
		return _simulation;
	}

	const SimulationSystem& Match::GetSimulation() const
	{
		return _simulation;
	}
}
