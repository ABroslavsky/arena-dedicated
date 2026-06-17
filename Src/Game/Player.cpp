#include "Game/Player.hpp"

#include <algorithm>
#include <cmath>

namespace Arena::Game
{
	void PlayerState::Reset()
	{
	}

	void PlayerState::ApplyInput(Player& player, const InputCommand& input, float tick_duration, std::uint32_t tick)
	{
		if (!player.alive)
		{
			return;
		}
		player.input_sequence = input.input_sequence;
		player.last_input_tick = tick;
		const float length = std::sqrt(input.move_x * input.move_x + input.move_y * input.move_y);
		if (length > 0.001f)
		{
			const float speed = input.dash && player.dash_cooldown <= 0.0f ? kDashSpeed : kMoveSpeed;
			player.velocity_x = (input.move_x / length) * speed;
			player.velocity_y = (input.move_y / length) * speed;
			if (input.dash && player.dash_cooldown <= 0.0f)
			{
				player.dash_cooldown = kDashCooldownSeconds;
			}
		}
		else
		{
			player.velocity_x = 0.0f;
			player.velocity_y = 0.0f;
		}
		if (input.attack)
		{
			player.attack_pending = true;
		}
		if (player.dash_cooldown > 0.0f)
		{
			player.dash_cooldown = std::max(0.0f, player.dash_cooldown - tick_duration);
		}
	}

	void PlayerState::Integrate(Player& player, float tick_duration)
	{
		if (!player.alive)
		{
			return;
		}
		player.x += player.velocity_x * tick_duration;
		player.y += player.velocity_y * tick_duration;
	}

	void PlayerState::ClampToMap(Player& player)
	{
		const float min_pos = kPlayerRadius;
		const float max_x = kMapWidth - kPlayerRadius;
		const float max_y = kMapHeight - kPlayerRadius;
		player.x = std::clamp(player.x, min_pos, max_x);
		player.y = std::clamp(player.y, min_pos, max_y);
	}

	void PlayerState::ResolveOverlap(Player& player, const Player& other)
	{
		if (!player.alive || !other.alive)
		{
			return;
		}
		const float dx = player.x - other.x;
		const float dy = player.y - other.y;
		const float distance_sq = dx * dx + dy * dy;
		const float min_distance = kPlayerRadius * 2.0f;
		if (distance_sq >= min_distance * min_distance || distance_sq < 0.0001f)
		{
			return;
		}
		const float distance = std::sqrt(distance_sq);
		const float overlap = min_distance - distance;
		player.x += (dx / distance) * overlap * 0.5f;
		player.y += (dy / distance) * overlap * 0.5f;
	}

	void PlayerState::ProcessAttack(Player& attacker, Player& target)
	{
		if (!attacker.alive || !target.alive || attacker.client_id == target.client_id)
		{
			return;
		}
		const float dx = attacker.x - target.x;
		const float dy = attacker.y - target.y;
		const float distance_sq = dx * dx + dy * dy;
		if (distance_sq > kAttackRange * kAttackRange)
		{
			return;
		}
		target.hp = static_cast<std::int16_t>(std::max(0, static_cast<int>(target.hp) - kAttackDamage));
		if (target.hp <= 0)
		{
			target.alive = false;
			target.velocity_x = 0.0f;
			target.velocity_y = 0.0f;
		}
	}
}
