#pragma once

#include "Core/IEventLoop.hpp"
#include "Core/ILogger.hpp"
#include "Net/TcpSocket.hpp"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace Arena::Core
{
	class Server;
	struct Config;
}

namespace Arena::Admin
{
	class AdminCommandHandler;

	class AdminServer
	{
	public:
		using ShutdownCallback = std::function<void()>;
		using LogLevelCallback = std::function<void(const std::string&)>;

		AdminServer(const Core::Config& config, Core::Server& server, Core::ILogger& logger);
		~AdminServer();
	public:
		bool Init(Core::IEventLoop& event_loop);
		void SetShutdownCallback(ShutdownCallback callback);
		void SetLogLevelCallback(LogLevelCallback callback);
		int ListenFd() const;
	private:
		void OnListenReadable();
		void OnClientReadable(int fd);
		void CloseClient(int fd);
		void ProcessLine(int fd, const std::string& line);
	private:
		const Core::Config& _config;
		std::unique_ptr<AdminCommandHandler> _command_handler;
		Net::TcpSocket _listen_socket;
		std::array<Net::TcpSocket, 4> _client_sockets;
		std::array<std::string, 4> _client_buffers;
		std::array<bool, 4> _client_active;
		ShutdownCallback _shutdown_callback;
		LogLevelCallback _log_level_callback;
		Core::IEventLoop* _event_loop;
	};

}
