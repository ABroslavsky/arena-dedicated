#pragma once

#include "Core/ILogger.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace Arena::Core
{
	struct Config
	{
		std::uint16_t game_port = 40000;
		std::uint16_t admin_port = 40001;
		std::uint32_t tick_rate = 60;
		std::uint32_t max_clients = 512;
		std::uint32_t max_matches = 64;
		std::uint32_t max_players_per_match = 16;
		std::uint32_t client_timeout_ms = 5000;
		std::uint32_t snapshot_rate = 20;
		std::uint32_t input_rate_limit = 60;
		LogLevel log_level = LogLevel::Info;
		std::string server_name = "arena-eu-1";
	};

	bool LoadConfig(std::string_view path, Config& config);

}
