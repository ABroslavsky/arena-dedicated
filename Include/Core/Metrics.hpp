#pragma once

#include "Core/Config.hpp"
#include "Core/IClock.hpp"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

namespace Arena::Core
{
	class Metrics
	{
	public:
		explicit Metrics(const Config& config);
	public:
		void SetClock(IClock* clock);
		void OnTick(double tick_ms);
		void OnClientConnected();
		void OnClientDisconnected();
		void OnMatchCreated();
		void OnMatchDestroyed();
		void OnPacketIn();
		void OnPacketOut();
		void OnPacketDropped();
		void OnMalformedPacket();
		void OnInputProcessed();
		void OnSnapshotSent();

		std::string FormatStats() const;

	private:
		std::string _server_name;
		std::uint32_t _tick_rate;
		IClock* _clock;
		std::uint64_t _start_time_ms;
		std::atomic<std::uint64_t> _ticks_total;
		std::atomic<std::uint32_t> _clients_active;
		std::atomic<std::uint32_t> _clients_total;
		std::atomic<std::uint32_t> _matches_active;
		std::atomic<std::uint64_t> _packets_in;
		std::atomic<std::uint64_t> _packets_out;
		std::atomic<std::uint64_t> _packets_dropped;
		std::atomic<std::uint64_t> _malformed_packets;
		std::atomic<std::uint64_t> _inputs_processed;
		std::atomic<std::uint64_t> _snapshots_sent;
		mutable std::mutex _tick_mutex;
		double _avg_tick_ms;
		double _max_tick_ms;
		std::uint64_t _tick_samples;
	};
}
