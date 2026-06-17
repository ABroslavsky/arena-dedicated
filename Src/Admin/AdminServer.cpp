#include "Admin/AdminServer.hpp"

#include "Admin/AdminCommandHandler.hpp"
#include "Core/EventFlags.hpp"
#include "Core/Server.hpp"

namespace Arena::Admin
{
	AdminServer::AdminServer(const Core::Config& config, Core::Server& server, Core::ILogger&)
	: _config(config)
	, _command_handler(std::make_unique<AdminCommandHandler>(server))
	, _listen_socket()
	, _client_sockets()
	, _client_buffers()
	, _client_active()
	, _shutdown_callback()
	, _log_level_callback()
	, _event_loop(nullptr)
	{
		for (bool& active : _client_active)
		{
			active = false;
		}
	}

	AdminServer::~AdminServer() = default;

	bool AdminServer::Init(Core::IEventLoop& event_loop)
	{
		_event_loop = &event_loop;
		const Net::SocketAddress address = Net::SocketAddress::AnyIpv4(_config.admin_port);
		if (!_listen_socket.Bind(address) || !_listen_socket.Listen(8))
		{
			return false;
		}
		_listen_socket.SetNonBlocking();
		return event_loop.Register(_listen_socket.Fd(), Core::PollEvent::Read,
		                           [this](std::uint32_t){ OnListenReadable(); });
	}

	void AdminServer::SetShutdownCallback(ShutdownCallback callback)
	{
		_shutdown_callback = std::move(callback);
	}

	void AdminServer::SetLogLevelCallback(LogLevelCallback callback)
	{
		_log_level_callback = std::move(callback);
	}

	int AdminServer::ListenFd() const
	{
		return _listen_socket.Fd();
	}

	void AdminServer::OnListenReadable()
	{
		for (std::size_t i = 0; i < _client_sockets.size(); ++i)
		{
			if (_client_active[i])
			{
				continue;
			}
			Net::SocketAddress client_address;
			Net::TcpSocket accepted;
			if (!_listen_socket.Accept(accepted, client_address))
			{
				return;
			}
			accepted.SetNonBlocking();
			_client_sockets[i] = std::move(accepted);
			_client_buffers[i].clear();
			_client_active[i] = true;
			if (_event_loop != nullptr)
			{
				const int fd = _client_sockets[i].Fd();
				_event_loop->Register(fd, Core::PollEvent::Read, [this, fd](std::uint32_t){ OnClientReadable(fd); });
			}
			return;
		}
	}

	void AdminServer::OnClientReadable(int fd)
	{
		for (std::size_t i = 0; i < _client_sockets.size(); ++i)
		{
			if (!_client_active[i] || _client_sockets[i].Fd() != fd)
			{
				continue;
			}
			std::array<std::uint8_t, 256> buffer{};
			const ssize_t bytes = _client_sockets[i].Recv(buffer.data(), buffer.size());
			if (bytes <= 0)
			{
				CloseClient(static_cast<int>(i));
				return;
			}
			_client_buffers[i].append(reinterpret_cast<const char*>(buffer.data()), static_cast<std::size_t>(bytes));
			std::size_t newline = _client_buffers[i].find('\n');
			while (newline != std::string::npos)
			{
				const std::string line = _client_buffers[i].substr(0, newline);
				_client_buffers[i].erase(0, newline + 1);
				ProcessLine(static_cast<int>(i), line);
				newline = _client_buffers[i].find('\n');
			}
			return;
		}
	}

	void AdminServer::CloseClient(int index)
	{
		if (index < 0 || static_cast<std::size_t>(index) >= _client_sockets.size())
		{
			return;
		}
		if (_event_loop != nullptr && _client_sockets[static_cast<std::size_t>(index)].Fd() >= 0)
		{
			_event_loop->Unregister(_client_sockets[static_cast<std::size_t>(index)].Fd());
		}
		_client_sockets[static_cast<std::size_t>(index)].Close();
		_client_buffers[static_cast<std::size_t>(index)].clear();
		_client_active[static_cast<std::size_t>(index)] = false;
	}

	void AdminServer::ProcessLine(int index, const std::string& line)
	{
		if (index < 0 || static_cast<std::size_t>(index) >= _client_sockets.size())
		{
			return;
		}
		const std::string response = _command_handler->Handle(line);
		if (!response.empty())
		{
			_client_sockets[static_cast<std::size_t>(index)].Send(
			    reinterpret_cast<const std::uint8_t*>(response.data()), response.size());
		}
		if (line == "SHUTDOWN" && _shutdown_callback)
		{
			_shutdown_callback();
		}
		if (line.rfind("LOGLEVEL", 0) == 0 && _log_level_callback)
		{
			const std::size_t space = line.find(' ');
			if (space != std::string::npos)
			{
				_log_level_callback(line.substr(space + 1));
			}
		}
	}
}
