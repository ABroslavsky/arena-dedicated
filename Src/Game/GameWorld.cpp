#include "Game/GameWorld.hpp"

namespace Arena::Game
{
	std::optional<std::uint32_t> GameWorld::AddPlayer(std::uint32_t client_id, std::string nickname)
	{
		for (std::size_t i = 0; i < _players.size(); ++i)
		{
			if (_occupied[i])
			{
				continue;
			}
			_occupied[i] = true;
			Player& player = _players[i];
			player.client_id = client_id;
			player.match_id = 0;
			player.nickname = std::move(nickname);
			player.x = kMapWidth * 0.5f;
			player.y = kMapHeight * 0.5f;
			player.velocity_x = 0.0f;
			player.velocity_y = 0.0f;
			player.hp = kMaxHp;
			player.alive = true;
			player.last_input_tick = 0;
			player.last_seen_ms = 0;
			player.input_sequence = 0;
			player.dash_cooldown = 0.0f;
			player.attack_pending = false;
			return static_cast<std::uint32_t>(i);
		}
		return std::nullopt;
	}

	bool GameWorld::RemovePlayer(std::uint32_t client_id)
	{
		for (std::size_t i = 0; i < _players.size(); ++i)
		{
			if (_occupied[i] && _players[i].client_id == client_id)
			{
				_occupied[i] = false;
				_players[i] = Player{};
				return true;
			}
		}
		return false;
	}

	Player* GameWorld::FindPlayer(std::uint32_t client_id)
	{
		for (std::size_t i = 0; i < _players.size(); ++i)
		{
			if (_occupied[i] && _players[i].client_id == client_id)
			{
				return &_players[i];
			}
		}
		return nullptr;
	}

	const Player* GameWorld::FindPlayer(std::uint32_t client_id) const
	{
		for (std::size_t i = 0; i < _players.size(); ++i)
		{
			if (_occupied[i] && _players[i].client_id == client_id)
			{
				return &_players[i];
			}
		}
		return nullptr;
	}

	std::size_t GameWorld::PlayerCount() const
	{
		std::size_t count = 0;
		for (bool occupied : _occupied)
		{
			if (occupied)
			{
				++count;
			}
		}
		return count;
	}

	std::array<Player, kMaxPlayersPerMatch>& GameWorld::Players()
	{
		return _players;
	}

	const std::array<Player, kMaxPlayersPerMatch>& GameWorld::Players() const
	{
		return _players;
	}
}
