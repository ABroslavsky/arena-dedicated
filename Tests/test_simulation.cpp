#include "Game/GameWorld.hpp"
#include "Game/Player.hpp"
#include "Game/SimulationSystem.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace Arena::Game;

int main()
{
	SimulationSystem simulation(1.0f / 60.0f);
	auto slot = simulation.GetWorld().AddPlayer(1, "alpha");
	assert(slot.has_value());
	Player* player = simulation.GetWorld().FindPlayer(1);
	assert(player != nullptr);
	InputCommand move{};
	move.move_x = 1.0f;
	move.move_y = 0.0f;
	simulation.QueueInput(1, move);
	simulation.Tick(1);
	assert(player->x > 500.0f);
	player->x = kPlayerRadius - 1.0f;
	simulation.Tick(2);
	assert(player->x >= kPlayerRadius);
	auto slot2 = simulation.GetWorld().AddPlayer(2, "beta");
	assert(slot2.has_value());
	Player* target = simulation.GetWorld().FindPlayer(2);
	assert(target != nullptr);
	target->x = player->x + 10.0f;
	target->y = player->y;
	InputCommand attack{};
	attack.attack = true;
	simulation.QueueInput(1, attack);
	simulation.Tick(3);
	assert(target->hp < kMaxHp);
	target->hp = 0;
	PlayerState state;
	state.ProcessAttack(*player, *target);
	assert(!target->alive);
	std::cout << "test_simulation passed\n";
	return 0;
}
