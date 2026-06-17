#pragma once

#include <string>

namespace Arena::Core
{
	class Server;
}

namespace Arena::Admin
{
	class AdminCommandHandler
	{
	public:
		explicit AdminCommandHandler(Core::Server& server);
	public:
		std::string Handle(const std::string& line);
	private:
		std::string HandleHelp() const;
		std::string HandleStats() const;
		std::string HandleClients() const;
		std::string HandleMatches() const;
		std::string HandleMatch(const std::string& argument) const;
		std::string HandleKick(const std::string& argument);
		std::string HandleShutdown();
		std::string HandleLogLevel(const std::string& argument);
	private:
		Core::Server& _server;
	};
}
