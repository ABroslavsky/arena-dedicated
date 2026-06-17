#include "Core/Config.hpp"

#include "Core/Logger.hpp"

#include <cctype>
#include <charconv>
#include <fstream>
#include <string>

namespace Arena::Core
{
	namespace
	{
		std::string_view Trim(std::string_view text)
		{
			while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())))
			{
				text.remove_prefix(1);
			}
			while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())))
			{
				text.remove_suffix(1);
			}
			return text;
		}

		template <typename T> bool ParseUint(std::string_view text, T& out)
		{
			text = Trim(text);
			if (text.empty())
			{
				return false;
			}
			T value = 0;
			const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
			if (result.ec != std::errc{} || result.ptr != text.data() + text.size())
			{
				return false;
			}
			out = value;
			return true;
		}

		bool ApplyKeyValue(std::string_view key, std::string_view value, Config& config)
		{
			if (key == "game_port")
			{
				return ParseUint(value, config.game_port);
			}
			if (key == "admin_port")
			{
				return ParseUint(value, config.admin_port);
			}
			if (key == "tick_rate")
			{
				return ParseUint(value, config.tick_rate);
			}
			if (key == "max_clients")
			{
				return ParseUint(value, config.max_clients);
			}
			if (key == "max_matches")
			{
				return ParseUint(value, config.max_matches);
			}
			if (key == "max_players_per_match")
			{
				return ParseUint(value, config.max_players_per_match);
			}
			if (key == "client_timeout_ms")
			{
				return ParseUint(value, config.client_timeout_ms);
			}
			if (key == "snapshot_rate")
			{
				return ParseUint(value, config.snapshot_rate);
			}
			if (key == "input_rate_limit")
			{
				return ParseUint(value, config.input_rate_limit);
			}
			if (key == "log_level")
			{
				config.log_level = ParseLogLevel(Trim(value));
				return true;
			}
			if (key == "server_name")
			{
				config.server_name = std::string(Trim(value));
				return true;
			}
			return true;
		}
	}

	bool LoadConfig(std::string_view path, Config& config)
	{
		std::ifstream input{std::string(path)};
		if (!input)
		{
			return false;
		}
		std::string line;
		while (std::getline(input, line))
		{
			std::string_view row = Trim(line);
			if (row.empty() || row.front() == '#')
			{
				continue;
			}
			const std::size_t separator = row.find('=');
			if (separator == std::string_view::npos)
			{
				continue;
			}
			const std::string_view key = Trim(row.substr(0, separator));
			const std::string_view value = Trim(row.substr(separator + 1));
			if (key.empty())
			{
				continue;
			}
			if (!ApplyKeyValue(key, value, config))
			{
				return false;
			}
		}
		return true;
	}

}
