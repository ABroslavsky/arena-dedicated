#include "Core/Metrics.hpp"

#include <cmath>
#include <sstream>

namespace Arena::Core
{
	Metrics::Metrics(const Config& config)
	: _server_name(config.server_name)
	, _tick_rate(config.tick_rate)
	, _clock(nullptr)
	, _start_time_ms(0)
	, _ticks_total(0)
	, _clients_active(0)
	, _clients_total(0)
	, _matches_active(0)
	, _packets_in(0)
	, _packets_out(0)
	, _packets_dropped(0)
	, _malformed_packets(0)
	, _inputs_processed(0)
	, _snapshots_sent(0)
	, _avg_tick_ms(0.0)
	, _max_tick_ms(0.0)
	, _tick_samples(0)
	{}

	void Metrics::SetClock(IClock* clock)
	{
		_clock = clock;
		if (_clock != nullptr)
		{
			_start_time_ms = _clock->NowMs();
		}
	}

	void Metrics::OnTick(double tick_ms)
	{
		++_ticks_total;
		std::lock_guard<std::mutex> lock(_tick_mutex);
		++_tick_samples;
		_avg_tick_ms += (tick_ms - _avg_tick_ms) / static_cast<double>(_tick_samples);
		if (tick_ms > _max_tick_ms)
		{
			_max_tick_ms = tick_ms;
		}
	}

	void Metrics::OnClientConnected()
	{
		++_clients_active;
		++_clients_total;
	}

	void Metrics::OnClientDisconnected()
	{
		if (_clients_active.load() > 0)
		{
			--_clients_active;
		}
	}

	void Metrics::OnMatchCreated()
	{
		++_matches_active;
	}

	void Metrics::OnMatchDestroyed()
	{
		if (_matches_active.load() > 0)
		{
			--_matches_active;
		}
	}

	void Metrics::OnPacketIn()
	{
		++_packets_in;
	}

	void Metrics::OnPacketOut()
	{
		++_packets_out;
	}

	void Metrics::OnPacketDropped()
	{
		++_packets_dropped;
	}

	void Metrics::OnMalformedPacket()
	{
		++_malformed_packets;
	}

	void Metrics::OnInputProcessed()
	{
		++_inputs_processed;
	}

	void Metrics::OnSnapshotSent()
	{
		++_snapshots_sent;
	}

	std::string Metrics::FormatStats() const
	{
		std::uint64_t uptime_seconds = 0;
		if (_clock != nullptr)
		{
			const std::uint64_t now_ms = _clock->NowMs();
			if (now_ms >= _start_time_ms)
			{
				uptime_seconds = (now_ms - _start_time_ms) / 1000ULL;
			}
		}
		double avg_tick = 0.0;
		double max_tick = 0.0;
		{
			std::lock_guard<std::mutex> lock(_tick_mutex);
			avg_tick = _avg_tick_ms;
			max_tick = _max_tick_ms;
		}
		std::ostringstream output;
		output << "server_name: " << _server_name << '\n'
		       << "uptime_seconds: " << uptime_seconds << '\n'
		       << "tick_rate: " << _tick_rate << '\n'
		       << "ticks_total: " << _ticks_total.load() << '\n'
		       << "clients_active: " << _clients_active.load() << '\n'
		       << "clients_total: " << _clients_total.load() << '\n'
		       << "matches_active: " << _matches_active.load() << '\n'
		       << "packets_in: " << _packets_in.load() << '\n'
		       << "packets_out: " << _packets_out.load() << '\n'
		       << "packets_dropped: " << _packets_dropped.load() << '\n'
		       << "malformed_packets: " << _malformed_packets.load() << '\n'
		       << "inputs_processed: " << _inputs_processed.load() << '\n'
		       << "snapshots_sent: " << _snapshots_sent.load() << '\n'
		       << "avg_tick_ms: " << avg_tick << '\n'
		       << "max_tick_ms: " << max_tick;
		return output.str();
	}
}
