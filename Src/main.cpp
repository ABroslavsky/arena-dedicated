#include "Core/Server.hpp"

#include "Core/Config.hpp"
#include "Core/Logger.hpp"
#include "Core/Time.hpp"

#include <iostream>
#include <memory>

int main(int argc, char** argv)
{
	std::string config_path = "config.ini";
	for (int i = 1; i < argc; ++i)
	{
		const std::string argument = argv[i];
		if (argument == "-c" && i + 1 < argc)
		{
			config_path = argv[++i];
		}
	}
	Arena::Core::Config config;
	if (!Arena::Core::LoadConfig(config_path, config))
	{
		std::cerr << "failed to load config: " << config_path << '\n';
		return 1;
	}
	auto logger = std::make_unique<Arena::Core::Logger>(std::cout);
	logger->SetLevel(config.log_level);
	auto clock = std::make_unique<Arena::Core::Time>();
	auto server = std::make_unique<Arena::Core::Server>(config, std::move(logger), std::move(clock));
	if (!server->Init())
	{
		std::cerr << "server initialization failed\n";
		return 1;
	}
	server->Run();
	return 0;
}
