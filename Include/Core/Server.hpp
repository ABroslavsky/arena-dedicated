#pragma once

#include "Core/ClientSlot.hpp"
#include "Core/Config.hpp"
#include "Core/IClock.hpp"
#include "Core/IEventLoop.hpp"
#include "Core/ILogger.hpp"
#include "Core/ISignalHandler.hpp"
#include "Core/Metrics.hpp"
#include "Core/Platform.hpp"
#include "Game/MatchManager.hpp"
#include "Net/Packet.hpp"
#include "Net/UdpSocket.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Arena::Admin
{
	class AdminServer;
}

namespace Arena::Core
{
	class Server
	{
	public:
		Server(Config config, std::unique_ptr<ILogger> logger, std::unique_ptr<IClock> clock);
		~Server();
	public:
		bool Init();
		void Run();
		void Shutdown();
		void ReloadConfig();

		Metrics& GetMetrics();
		Game::MatchManager& GetMatchManager();
		ILogger& GetLogger();
		const Config& GetConfig() const;
		std::vector<ClientSlot*> GetActiveClients();
		void RequestShutdown();
		void KickClient(std::uint32_t client_id);
	private:
		using ClientArray = std::array<ClientSlot, 512>;

		bool SetupUdp();
		void RegisterHandlers();
		void OnUdpReadable();
		void OnTimerTick();
		void OnSignalReadable();
		void ProcessTick();
		void HandlePacket(const Net::SocketAddress& source, const std::uint8_t* data, std::size_t size);
		void HandleClientHello(ClientSlot& client, const Net::PacketHeader& header, const std::uint8_t* payload,
		                       std::size_t payload_size);
		void HandleClientJoin(ClientSlot& client, const Net::PacketHeader& header, const std::uint8_t* payload,
		                      std::size_t payload_size);
		void HandleClientInput(ClientSlot& client, const Net::PacketHeader& header, const std::uint8_t* payload,
		                       std::size_t payload_size);
		void HandleClientPing(ClientSlot& client, const Net::PacketHeader& header, const std::uint8_t* payload,
		                      std::size_t payload_size);
		void HandleClientDisconnect(ClientSlot& client);
		void SendSnapshots();
		void CheckTimeouts();
		void DisconnectClient(ClientSlot& client, const std::string& reason);
		ClientSlot* FindClientById(std::uint32_t client_id);
		ClientSlot* FindOrCreateClient(const Net::SocketAddress& address);
		ClientSlot* AllocateClient();
		void FreeClient(ClientSlot& client);
		void SendPacket(const Net::SocketAddress& destination, Net::PacketType type, std::uint32_t client_id,
		                std::uint32_t tick, const std::uint8_t* payload, std::size_t payload_size, bool reliable);
	private:
		Config _config;
		std::unique_ptr<ILogger> _logger;
		std::unique_ptr<IClock> _clock;
		Metrics _metrics;
		Game::MatchManager _match_manager;
		std::unique_ptr<IEventLoop> _event_loop;
		std::unique_ptr<ISignalHandler> _signal_handler;
		Net::UdpSocket _udp_socket;
		std::unique_ptr<Admin::AdminServer> _admin_server;
		ClientArray _clients;
		std::uint32_t _next_client_id;
		std::uint32_t _current_tick;
		std::uint32_t _snapshot_interval;
		std::array<std::uint8_t, Net::kMaxPacketSize> _recv_buffer;
		bool _running;
	};

}
