#include "Game/SimulationSystem.hpp"

#include <cmath>
#include <limits>
#include <vector>

namespace Arena::Game
{
	SimulationSystem::SimulationSystem(float tick_duration)
	: _tick_duration(tick_duration)
	, _world()
	, _grid()
	, _player_state()
	, _pending_inputs()
	, _current_tick(0)
	{
		for (auto& input : _pending_inputs)
		{
			input.reset();
		}
	}

	void SimulationSystem::Reset()
	{
		_world = GameWorld{};
		_grid.Reset();
		for (auto& input : _pending_inputs)
		{
			input.reset();
		}
		_current_tick = 0;
	}

	void SimulationSystem::QueueInput(std::uint32_t client_id, const InputCommand& input)
	{
		for (std::size_t i = 0; i < _world.Players().size(); ++i)
		{
			Player& player = _world.Players()[i];
			if (player.client_id == client_id)
			{
				_pending_inputs[i] = input;
				return;
			}
		}
	}

	void SimulationSystem::Tick(std::uint32_t tick)
	{
		_current_tick = tick;
		ProcessInputs(tick);
		UpdateMovement(_tick_duration);
		ResolveCollisions();
		ProcessAttacks();
	}

	GameWorld& SimulationSystem::GetWorld()
	{
		return _world;
	}

	const GameWorld& SimulationSystem::GetWorld() const
	{
		return _world;
	}

	void SimulationSystem::ProcessInputs(std::uint32_t tick)
	{
		auto& players = _world.Players();
		for (std::size_t i = 0; i < players.size(); ++i)
		{
			if (!_pending_inputs[i].has_value())
			{
				continue;
			}
			_player_state.ApplyInput(players[i], _pending_inputs[i].value(), _tick_duration, tick);
			_pending_inputs[i].reset();
		}
	}

	void SimulationSystem::UpdateMovement(float tick_duration)
	{
		for (auto& player : _world.Players())
		{
			if (player.client_id == 0)
			{
				continue;
			}
			_player_state.Integrate(player, tick_duration);
			_player_state.ClampToMap(player);
		}
	}

	void SimulationSystem::ResolveCollisions()
	{
		_grid.Reset();
		std::vector<std::uint32_t> active_indices;
		auto& players = _world.Players();
		for (std::uint32_t i = 0; i < players.size(); ++i)
		{
			Player& player = players[i];
			if (player.client_id == 0 || !player.alive)
			{
				continue;
			}
			active_indices.push_back(i);
			_grid.Insert(i, player.x, player.y);
		}
		for (const std::uint32_t index : active_indices)
		{
			Player& player = players[index];
			std::vector<std::uint32_t> nearby;
			_grid.QueryNearby(player.x, player.y, kPlayerRadius * 2.0f, nearby);
			for (const std::uint32_t other_index : nearby)
			{
				if (other_index == index)
				{
					continue;
				}
				_player_state.ResolveOverlap(player, players[other_index]);
				_player_state.ClampToMap(player);
			}
		}
	}

	void SimulationSystem::ProcessAttacks()
	{
		auto& players = _world.Players();
		for (auto& attacker : players)
		{
			if (attacker.client_id == 0 || !attacker.alive || !attacker.attack_pending)
			{
				continue;
			}
			attacker.attack_pending = false;
			float best_distance = std::numeric_limits<float>::max();
			Player* best_target = nullptr;
			for (auto& target : players)
			{
				if (target.client_id == 0 || !target.alive || target.client_id == attacker.client_id)
				{
					continue;
				}
				const float dx = attacker.x - target.x;
				const float dy = attacker.y - target.y;
				const float distance_sq = dx * dx + dy * dy;
				if (distance_sq <= kAttackRange * kAttackRange && distance_sq < best_distance)
				{
					best_distance = distance_sq;
					best_target = &target;
				}
			}
			if (best_target != nullptr)
			{
				_player_state.ProcessAttack(attacker, *best_target);
			}
		}
	}
}
