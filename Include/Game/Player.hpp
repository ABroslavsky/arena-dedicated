#pragma once

#include "Net/Packet.hpp"
#include "Net/SocketAddress.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace Arena::Game
{
	constexpr float kMapWidth = 1000.0f;
	constexpr float kMapHeight = 1000.0f;
	constexpr float kPlayerRadius = 16.0f;
	constexpr float kMoveSpeed = 200.0f;
	constexpr float kDashSpeed = 400.0f;
	constexpr float kDashCooldownSeconds = 2.0f;
	constexpr float kAttackRange = 48.0f;
	constexpr std::int16_t kAttackDamage = 25;
	constexpr std::int16_t kMaxHp = 100;

	struct InputCommand
	{
		std::uint32_t input_sequence;
		std::uint32_t client_timestamp_ms;
		float move_x;
		float move_y;
		bool attack;
		bool dash;
	};

	struct Player
	{
		std::uint32_t client_id;
		std::uint32_t match_id;
		std::string nickname;
		float x;
		float y;
		float velocity_x;
		float velocity_y;
		std::int16_t hp;
		bool alive;
		std::uint32_t last_input_tick;
		std::uint64_t last_seen_ms;
		std::uint32_t input_sequence;
		float dash_cooldown;
		bool attack_pending;
	};

	class PlayerState
	{
	public:
		void Reset();
		void ApplyInput(Player& player, const InputCommand& input, float tick_duration, std::uint32_t tick);
		void Integrate(Player& player, float tick_duration);
		void ClampToMap(Player& player);
		void ResolveOverlap(Player& player, const Player& other);
		void ProcessAttack(Player& attacker, Player& target);
	};
}
