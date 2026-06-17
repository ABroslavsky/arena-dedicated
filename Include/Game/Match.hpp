#pragma once

#include "Game/SimulationSystem.hpp"

#include <cstdint>
#include <string>

namespace Arena::Game
{
	class Match
	{
	public:
		Match(std::uint32_t match_id, float tick_duration);
	public:
		std::uint32_t GetId() const;
		std::size_t PlayerCount() const;
		bool HasPlayer(std::uint32_t client_id) const;
		bool AddPlayer(std::uint32_t client_id, std::string nickname);
		bool RemovePlayer(std::uint32_t client_id);
		void QueueInput(std::uint32_t client_id, const InputCommand& input);
		void Tick(std::uint32_t tick);
		SimulationSystem& GetSimulation();
		const SimulationSystem& GetSimulation() const;

	private:
		std::uint32_t _match_id;
		SimulationSystem _simulation;
	};
}
