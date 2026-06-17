#include "Admin/AdminCommandHandler.hpp"

#include "Core/Logger.hpp"
#include "Core/Server.hpp"
#include "Game/Match.hpp"
#include "Game/Player.hpp"

#include <sstream>

namespace Arena::Admin
{
	AdminCommandHandler::AdminCommandHandler(Core::Server& server) 
	: _server(server)
	{}

	std::string AdminCommandHandler::Handle(const std::string& line)
	{
		if (line.empty())
		{
			return "";
		}
		const std::size_t space = line.find(' ');
		const std::string command = space == std::string::npos ? line : line.substr(0, space);
		const std::string argument = space == std::string::npos ? "" : line.substr(space + 1);
		if (command == "HELP")
		{
			return HandleHelp();
		}
		if (command == "STATS")
		{
			return HandleStats();
		}
		if (command == "CLIENTS")
		{
			return HandleClients();
		}
		if (command == "MATCHES")
		{
			return HandleMatches();
		}
		if (command == "MATCH")
		{
			return HandleMatch(argument);
		}
		if (command == "KICK")
		{
			return HandleKick(argument);
		}
		if (command == "SHUTDOWN")
		{
			return HandleShutdown();
		}
		if (command == "LOGLEVEL")
		{
			return HandleLogLevel(argument);
		}
		return "error: unknown command\n";
	}

	std::string AdminCommandHandler::HandleHelp() const
	{
		return "HELP\nSTATS\nCLIENTS\nMATCHES\nMATCH <id>\nKICK <client_id>\nSHUTDOWN\nLOGLEVEL "
		       "debug|info|warn|error\n";
	}

	std::string AdminCommandHandler::HandleStats() const
	{
		return _server.GetMetrics().FormatStats() + "\n";
	}

	std::string AdminCommandHandler::HandleClients() const
	{
		std::ostringstream output;
		for (Core::ClientSlot* client : _server.GetActiveClients())
		{
			if (client == nullptr || !client->active)
			{
				continue;
			}
			output << "client_id=" << client->client_id << " match_id=" << client->match_id
			       << " nickname=" << client->nickname << " addr=" << client->address.ToString() << '\n';
		}
		return output.str();
	}

	std::string AdminCommandHandler::HandleMatches() const
	{
		std::ostringstream output;
		for (const std::uint32_t match_id : _server.GetMatchManager().GetActiveMatchIds())
		{
			const Game::Match* match = _server.GetMatchManager().FindMatch(match_id);
			if (match == nullptr)
			{
				continue;
			}
			output << "match_id=" << match_id << " players=" << match->PlayerCount() << '\n';
		}
		return output.str();
	}

	std::string AdminCommandHandler::HandleMatch(const std::string& argument) const
	{
		if (argument.empty())
		{
			return "error: match id required\n";
		}
		const std::uint32_t match_id = static_cast<std::uint32_t>(std::stoul(argument));
		const Game::Match* match = _server.GetMatchManager().FindMatch(match_id);
		if (match == nullptr)
		{
			return "error: match not found\n";
		}
		std::ostringstream output;
		output << "match_id=" << match_id << " players=" << match->PlayerCount() << '\n';
		const auto& players = match->GetSimulation().GetWorld().Players();
		for (const Game::Player& player : players)
		{
			if (player.client_id == 0)
			{
				continue;
			}
			output << "  client_id=" << player.client_id << " nickname=" << player.nickname << " x=" << player.x
			       << " y=" << player.y << " hp=" << player.hp << " alive=" << (player.alive ? 1 : 0) << '\n';
		}
		return output.str();
	}

	std::string AdminCommandHandler::HandleKick(const std::string& argument)
	{
		if (argument.empty())
		{
			return "error: client id required\n";
		}
		const std::uint32_t client_id = static_cast<std::uint32_t>(std::stoul(argument));
		bool found = false;
		for (Core::ClientSlot* client : _server.GetActiveClients())
		{
			if (client != nullptr && client->active && client->client_id == client_id)
			{
				found = true;
				break;
			}
		}
		if (!found)
		{
			return "error: client not found\n";
		}
		_server.KickClient(client_id);
		return "ok\n";
	}

	std::string AdminCommandHandler::HandleShutdown()
	{
		_server.RequestShutdown();
		return "ok\n";
	}

	std::string AdminCommandHandler::HandleLogLevel(const std::string& argument)
	{
		if (argument.empty())
		{
			return "error: level required\n";
		}
		_server.GetLogger().SetLevel(Core::ParseLogLevel(argument));
		return "ok\n";
	}
}
