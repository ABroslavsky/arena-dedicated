#include "Core/Server.hpp"

#include "Admin/AdminServer.hpp"
#include "Core/EventFlags.hpp"
#include "Core/Logger.hpp"
#include "Core/Platform.hpp"
#include "Game/Match.hpp"
#include "Net/ProtocolCodec.hpp"

#include <random>
#include <sstream>

namespace Arena::Core
{
	using Admin::AdminServer;
	using Game::InputCommand;
	using Game::Match;
	using Game::MatchManager;
	using Game::Player;
	using Net::ClientInputPayload;
	using Net::ClientJoinPayload;
	using Net::ClientPingPayload;
	using Net::kMaxNicknameLength;
	using Net::kMaxPacketSize;
	using Net::kMaxPayloadSize;
	using Net::PacketHeader;
	using Net::PacketType;
	using Net::PlayerSnapshot;
	using Net::ProtocolCodec;
	using Net::ReliableAckPayload;
	using Net::ServerAcceptPayload;
	using Net::ServerChallengePayload;
	using Net::ServerPongPayload;
	using Net::ServerSnapshotPayload;
	using Net::SocketAddress;
	using Security::RateLimiter;

	namespace
	{

		std::uint32_t GenerateChallenge()
		{
			static thread_local std::mt19937 generator{std::random_device{}()};
			return generator();
		}

	}

	Server::Server(Config config, std::unique_ptr<ILogger> logger, std::unique_ptr<IClock> clock)
	: _config(std::move(config))
	, _logger(std::move(logger))
	, _clock(std::move(clock))
	, _metrics(_config)
	, _match_manager(_config)
	, _event_loop(CreateEventLoop())
	, _signal_handler(CreateSignalHandler())
	, _udp_socket()
	, _admin_server()
	, _next_client_id(1)
	, _current_tick(0)
	, _snapshot_interval(_config.snapshot_rate > 0 ? _config.tick_rate / _config.snapshot_rate : 3)
	, _recv_buffer()
	, _running(false)
	{
		if (_snapshot_interval == 0)
		{
			_snapshot_interval = 1;
		}
		for (ClientSlot& client : _clients)
		{
			client.active = false;
			client.client_id = 0;
			client.state = ClientState::Disconnected;
			client.match_id = 0;
			client.challenge = 0;
			client.input_limiter = RateLimiter(_config.input_rate_limit);
		}
		_metrics.SetClock(_clock.get());
	}

	Server::~Server() = default;

	bool Server::Init()
	{
		if (!_signal_handler->Init())
		{
			return false;
		}
		if (!SetupUdp())
		{
			return false;
		}
		_admin_server = std::make_unique<AdminServer>(_config, *this, *_logger);
		if (!_admin_server->Init(*_event_loop))
		{
			return false;
		}
		_admin_server->SetShutdownCallback([this](){ RequestShutdown(); });
		_admin_server->SetLogLevelCallback(
		    [this](const std::string& level){ _logger->SetLevel(ParseLogLevel(level)); });
		RegisterHandlers();
		std::ostringstream message;
		message << "server started game_port=" << _config.game_port << " admin_port=" << _config.admin_port;
		_logger->Log(LogLevel::Info, message.str());
		return true;
	}

	void Server::RegisterHandlers()
	{
		const std::uint32_t tick_rate = _config.tick_rate > 0 ? _config.tick_rate : 60;
		_event_loop->Register(_udp_socket.Fd(), PollEvent::Read, [this](std::uint32_t){ OnUdpReadable(); });
		_event_loop->RegisterTick(tick_rate, [this](std::uint32_t){ OnTimerTick(); });
		_event_loop->Register(_signal_handler->Fd(), PollEvent::Read, [this](std::uint32_t){ OnSignalReadable(); });
	}

	bool Server::SetupUdp()
	{
		const SocketAddress address = SocketAddress::AnyIpv4(_config.game_port);
		if (!_udp_socket.Bind(address))
		{
			return false;
		}
		_udp_socket.SetNonBlocking();
		return true;
	}

	void Server::Run()
	{
		_running = true;
		while (_running && !_signal_handler->IsShutdownRequested())
		{
			if (_signal_handler->IsReloadRequested())
			{
				ReloadConfig();
				_signal_handler->ClearReloadRequest();
			}
			_event_loop->RunOnce(100);
			for (ClientSlot& client : _clients)
			{
				if (client.active)
				{
					client.reliability.ProcessRetransmits();
				}
			}
		}
		Shutdown();
	}

	void Server::Shutdown()
	{
		_running = false;
		for (ClientSlot& client : _clients)
		{
			if (client.active)
			{
				DisconnectClient(client, "server shutdown");
			}
		}
		_logger->Log(LogLevel::Info, _metrics.FormatStats());
	}

	void Server::ReloadConfig()
	{
		Config updated = _config;
		if (LoadConfig("config.ini", updated))
		{
			_config.log_level = updated.log_level;
			_logger->SetLevel(_config.log_level);
			_logger->Log(LogLevel::Info, "config reloaded");
		}
	}

	Metrics& Server::GetMetrics()
	{
		return _metrics;
	}

	MatchManager& Server::GetMatchManager()
	{
		return _match_manager;
	}

	ILogger& Server::GetLogger()
	{
		return *_logger;
	}

	const Config& Server::GetConfig() const
	{
		return _config;
	}

	std::vector<ClientSlot*> Server::GetActiveClients()
	{
		std::vector<ClientSlot*> clients;
		for (ClientSlot& client : _clients)
		{
			if (client.active)
			{
				clients.push_back(&client);
			}
		}
		return clients;
	}

	void Server::RequestShutdown()
	{
		_running = false;
	}

	void Server::OnUdpReadable()
	{
		while (true)
		{
			SocketAddress source;
			const ssize_t bytes = _udp_socket.RecvFrom(_recv_buffer.data(), _recv_buffer.size(), source);
			if (bytes <= 0)
			{
				break;
			}
			_metrics.OnPacketIn();
			HandlePacket(source, _recv_buffer.data(), static_cast<std::size_t>(bytes));
		}
	}

	void Server::OnTimerTick()
	{
		ProcessTick();
	}

	void Server::OnSignalReadable()
	{
		_signal_handler->Process();
	}

	void Server::ProcessTick()
	{
		const std::uint64_t start_us = _clock->NowUs();
		++_current_tick;
		_match_manager.CleanupEmptyMatches();
		for (const std::uint32_t match_id : _match_manager.GetActiveMatchIds())
		{
			Match* match = _match_manager.FindMatch(match_id);
			if (match != nullptr)
			{
				match->Tick(_current_tick);
			}
		}
		CheckTimeouts();
		if (_current_tick % _snapshot_interval == 0)
		{
			SendSnapshots();
		}
		const double tick_ms = static_cast<double>(_clock->NowUs() - start_us) / 1000.0;
		_metrics.OnTick(tick_ms);
	}

	void Server::HandlePacket(const SocketAddress& source, const std::uint8_t* data, std::size_t size)
	{
		const auto decoded = ProtocolCodec::Decode(std::span<const std::uint8_t>(data, size));
		if (!decoded.has_value())
		{
			_metrics.OnMalformedPacket();
			return;
		}
		ClientSlot* client = nullptr;
		if (decoded->header.client_id != 0)
		{
			client = FindClientById(decoded->header.client_id);
		}
		if (client == nullptr)
		{
			client = FindOrCreateClient(source);
		}
		if (client == nullptr)
		{
			_metrics.OnPacketDropped();
			return;
		}
		client->address = source;
		client->last_seen_ms = _clock->NowMs();
		if (!client->reliability.OnReceive(decoded->header, decoded->payload.data(), decoded->header.payload_size))
		{
			ReliableAckPayload ack{};
			ack.ack_sequence = decoded->header.sequence;
			SendPacket(client->address, PacketType::ReliableAck, client->client_id, _current_tick,
			           reinterpret_cast<const std::uint8_t*>(&ack), sizeof(ack), true);
			return;
		}
		const PacketType type = static_cast<PacketType>(decoded->header.type);
		switch (type)
		{
		case PacketType::ClientHello:
			HandleClientHello(*client, decoded->header, decoded->payload.data(), decoded->header.payload_size);
			break;
		case PacketType::ClientJoin:
			HandleClientJoin(*client, decoded->header, decoded->payload.data(), decoded->header.payload_size);
			break;
		case PacketType::ClientInput:
			HandleClientInput(*client, decoded->header, decoded->payload.data(), decoded->header.payload_size);
			break;
		case PacketType::ClientPing:
			HandleClientPing(*client, decoded->header, decoded->payload.data(), decoded->header.payload_size);
			break;
		case PacketType::ClientDisconnect:
			HandleClientDisconnect(*client);
			break;
		default:
			break;
		}
	}

	void Server::HandleClientHello(ClientSlot& client, const PacketHeader&, const std::uint8_t*, std::size_t)
	{
		if (client.client_id == 0)
		{
			return;
		}
		client.state = ClientState::HelloReceived;
		client.challenge = GenerateChallenge();
		client.reliability.SetClock(_clock.get());
		const std::uint32_t bound_client_id = client.client_id;
		client.reliability.SetSendCallback([this, bound_client_id](const std::uint8_t* data, std::size_t size)
		{
			ClientSlot* target = FindClientById(bound_client_id);
			if (target != nullptr)
			{
				_udp_socket.SendTo(data, size, target->address);
				_metrics.OnPacketOut();
			}
		});
		ServerChallengePayload payload{};
		payload.challenge = client.challenge;
		payload.server_time_ms = static_cast<std::uint32_t>(_clock->NowMs());
		client.reliability.SendReliable(PacketType::ServerChallenge, client.client_id, _current_tick,
		                                reinterpret_cast<const std::uint8_t*>(&payload), sizeof(payload));
		_metrics.OnPacketOut();
		std::ostringstream message;
		message << "client hello id=" << client.client_id << " addr=" << client.address.ToString();
		_logger->Log(LogLevel::Info, message.str());
	}

	void Server::HandleClientJoin(ClientSlot& client, const PacketHeader&, const std::uint8_t* payload,
	                              std::size_t payload_size)
	{
		if (client.state != ClientState::HelloReceived || payload_size < sizeof(ClientJoinPayload))
		{
			return;
		}
		ClientJoinPayload join_payload{};
		std::memcpy(&join_payload, payload, sizeof(join_payload));
		join_payload.nickname[kMaxNicknameLength - 1] = '\0';
		client.nickname = join_payload.nickname;
		Match* match = _match_manager.FindOrCreateMatch();
		if (match == nullptr)
		{
			return;
		}
		const bool new_match = match->PlayerCount() == 0;
		if (!match->AddPlayer(client.client_id, client.nickname))
		{
			return;
		}
		if (new_match)
		{
			_metrics.OnMatchCreated();
		}
		client.match_id = match->GetId();
		client.state = ClientState::Joined;
		_metrics.OnClientConnected();
		ServerAcceptPayload accept{};
		accept.client_id = client.client_id;
		accept.match_id = client.match_id;
		accept.tick = _current_tick;
		client.reliability.SendReliable(PacketType::ServerAccept, client.client_id, _current_tick,
		                                reinterpret_cast<const std::uint8_t*>(&accept), sizeof(accept));
		_metrics.OnPacketOut();
		std::ostringstream message;
		message << "client joined id=" << client.client_id << " match_id=" << client.match_id
		        << " nickname=" << client.nickname;
		_logger->Log(LogLevel::Info, message.str());
	}

	void Server::HandleClientInput(ClientSlot& client, const PacketHeader&, const std::uint8_t* payload,
	                               std::size_t payload_size)
	{
		if (client.state != ClientState::Joined || payload_size < sizeof(ClientInputPayload))
		{
			return;
		}
		if (!client.input_limiter.Allow(_clock->NowMs()))
		{
			_metrics.OnPacketDropped();
			if (client.input_limiter.ViolationCount() >= _config.input_rate_limit * 3)
			{
				DisconnectClient(client, "rate limit exceeded");
			}
			return;
		}
		ClientInputPayload input_payload{};
		std::memcpy(&input_payload, payload, sizeof(input_payload));
		Match* match = _match_manager.FindMatch(client.match_id);
		if (match == nullptr)
		{
			return;
		}
		InputCommand input{};
		input.input_sequence = input_payload.input_sequence;
		input.client_timestamp_ms = input_payload.client_timestamp_ms;
		input.move_x = input_payload.move_x;
		input.move_y = input_payload.move_y;
		input.attack = input_payload.attack != 0;
		input.dash = input_payload.dash != 0;
		match->QueueInput(client.client_id, input);
		_metrics.OnInputProcessed();
	}

	void Server::HandleClientPing(ClientSlot& client, const PacketHeader&, const std::uint8_t* payload,
	                              std::size_t payload_size)
	{
		if (payload_size < sizeof(ClientPingPayload))
		{
			return;
		}
		ClientPingPayload ping{};
		std::memcpy(&ping, payload, sizeof(ping));
		ServerPongPayload pong{};
		pong.client_timestamp_ms = ping.client_timestamp_ms;
		pong.server_timestamp_ms = static_cast<std::uint32_t>(_clock->NowMs());
		SendPacket(client.address, PacketType::ServerPong, client.client_id, _current_tick,
		           reinterpret_cast<const std::uint8_t*>(&pong), sizeof(pong), false);
	}

	void Server::HandleClientDisconnect(ClientSlot& client)
	{
		DisconnectClient(client, "client disconnect");
	}

	void Server::SendSnapshots()
	{
		for (const std::uint32_t match_id : _match_manager.GetActiveMatchIds())
		{
			const Match* match = _match_manager.FindMatch(match_id);
			if (match == nullptr)
			{
				continue;
			}
			std::array<std::uint8_t, kMaxPayloadSize> payload_buffer{};
			ServerSnapshotPayload header{};
			header.match_id = match_id;
			header.tick = _current_tick;
			header.player_count = 0;
			std::size_t offset = sizeof(ServerSnapshotPayload);
			const auto& players = match->GetSimulation().GetWorld().Players();
			for (const Game::Player& player : players)
			{
				if (player.client_id == 0)
				{
					continue;
				}
				if (offset + sizeof(PlayerSnapshot) > payload_buffer.size())
				{
					break;
				}
				PlayerSnapshot snapshot{};
				snapshot.client_id = player.client_id;
				snapshot.x = player.x;
				snapshot.y = player.y;
				snapshot.hp = player.hp;
				snapshot.alive = player.alive ? 1 : 0;
				std::memcpy(payload_buffer.data() + offset, &snapshot, sizeof(snapshot));
				offset += sizeof(snapshot);
				++header.player_count;
			}
			std::memcpy(payload_buffer.data(), &header, sizeof(header));
			for (ClientSlot& client : _clients)
			{
				if (!client.active || client.state != ClientState::Joined || client.match_id != match_id)
				{
					continue;
				}
				SendPacket(client.address, PacketType::ServerSnapshot, client.client_id, _current_tick,
				           payload_buffer.data(), offset, false);
				_metrics.OnSnapshotSent();
			}
		}
	}

	void Server::CheckTimeouts()
	{
		const std::uint64_t now_ms = _clock->NowMs();
		for (ClientSlot& client : _clients)
		{
			if (!client.active || client.state == ClientState::Disconnected)
			{
				continue;
			}
			if (client.last_seen_ms > 0 && now_ms - client.last_seen_ms > _config.client_timeout_ms)
			{
				DisconnectClient(client, "timeout");
			}
		}
	}

	void Server::DisconnectClient(ClientSlot& client, const std::string& reason)
	{
		if (!client.active)
		{
			return;
		}
		if (client.match_id != 0)
		{
			_match_manager.RemovePlayerFromMatch(client.match_id, client.client_id);
		}
		std::ostringstream message;
		message << "client disconnected id=" << client.client_id << " reason=" << reason;
		_logger->Log(LogLevel::Info, message.str());
		_metrics.OnClientDisconnected();
		FreeClient(client);
	}

	ClientSlot* Server::FindClientById(std::uint32_t client_id)
	{
		for (ClientSlot& client : _clients)
		{
			if (client.active && client.client_id == client_id)
			{
				return &client;
			}
		}
		return nullptr;
	}

	ClientSlot* Server::FindOrCreateClient(const SocketAddress& address)
	{
		for (ClientSlot& client : _clients)
		{
			if (client.active && client.address.Native().sin_addr.s_addr == address.Native().sin_addr.s_addr &&
			    client.address.Native().sin_port == address.Native().sin_port)
			{
				return &client;
			}
		}
		return AllocateClient();
	}

	ClientSlot* Server::AllocateClient()
	{
		std::size_t active_count = 0;
		for (const ClientSlot& client : _clients)
		{
			if (client.active)
			{
				++active_count;
			}
		}
		if (active_count >= _config.max_clients)
		{
			return nullptr;
		}
		for (ClientSlot& client : _clients)
		{
			if (!client.active)
			{
				client.active = true;
				client.client_id = _next_client_id++;
				client.state = ClientState::Disconnected;
				client.match_id = 0;
				client.challenge = 0;
				client.nickname.clear();
				client.last_seen_ms = _clock->NowMs();
				client.reliability.Reset();
				client.reliability.SetClock(_clock.get());
				client.input_limiter = RateLimiter(_config.input_rate_limit);
				return &client;
			}
		}
		return nullptr;
	}

	void Server::FreeClient(ClientSlot& client)
	{
		client.active = false;
		client.client_id = 0;
		client.state = ClientState::Disconnected;
		client.match_id = 0;
		client.challenge = 0;
		client.nickname.clear();
		client.reliability.Reset();
		client.input_limiter.Reset();
	}

	void Server::SendPacket(const SocketAddress& destination, PacketType type, std::uint32_t client_id,
	                        std::uint32_t tick, const std::uint8_t* payload, std::size_t payload_size, bool reliable)
	{
		std::array<std::uint8_t, kMaxPacketSize> buffer{};
		const PacketHeader header =
		    ProtocolCodec::MakeHeader(type, client_id, tick, static_cast<std::uint16_t>(payload_size), 0, 0);
		const std::size_t size = ProtocolCodec::Encode(header, std::span<const std::uint8_t>(payload, payload_size),
		                                               buffer.data(), buffer.size());
		if (size == 0)
		{
			return;
		}
		if (reliable)
		{
			ClientSlot* client = FindClientById(client_id);
			if (client != nullptr)
			{
				client->reliability.SendReliable(type, client_id, tick, payload, payload_size);
				return;
			}
		}
		_udp_socket.SendTo(buffer.data(), size, destination);
		_metrics.OnPacketOut();
	}

	void Server::KickClient(std::uint32_t client_id)
	{
		ClientSlot* client = FindClientById(client_id);
		if (client != nullptr)
		{
			DisconnectClient(*client, "kicked by admin");
		}
	}
}
