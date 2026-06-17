#pragma once

#include "Game/GameWorld.hpp"
#include "Game/SpatialGrid.hpp"

#include <array>
#include <cstdint>

namespace Arena::Game
{
	class SimulationSystem
	{
	public:
		explicit SimulationSystem(float tick_duration);
	public:
		void Reset();
		void QueueInput(std::uint32_t client_id, const InputCommand& input);
		void Tick(std::uint32_t tick);
		GameWorld& GetWorld();
		const GameWorld& GetWorld() const;
	private:
		void ProcessInputs(std::uint32_t tick);
		void UpdateMovement(float tick_duration);
		void ResolveCollisions();
		void ProcessAttacks();
	private:
		float _tick_duration;
		GameWorld _world;
		SpatialGrid _grid;
		PlayerState _player_state;
		std::array<std::optional<InputCommand>, kMaxPlayersPerMatch> _pending_inputs;
		std::uint32_t _current_tick;
	};
}
