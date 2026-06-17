#pragma once

#include "Game/Player.hpp"

#include <array>
#include <cstdint>
#include <optional>

namespace Arena::Game
{
	constexpr std::size_t kMaxPlayersPerMatch = 16;

	class GameWorld
	{
	public:
		std::optional<std::uint32_t> AddPlayer(std::uint32_t client_id, std::string nickname);
		bool RemovePlayer(std::uint32_t client_id);
		Player* FindPlayer(std::uint32_t client_id);
		const Player* FindPlayer(std::uint32_t client_id) const;
		std::size_t PlayerCount() const;
		std::array<Player, kMaxPlayersPerMatch>& Players();
		const std::array<Player, kMaxPlayersPerMatch>& Players() const;

	private:
		std::array<Player, kMaxPlayersPerMatch> _players{};
		std::array<bool, kMaxPlayersPerMatch> _occupied{};
	};
}
