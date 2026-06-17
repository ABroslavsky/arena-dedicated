#pragma once

#include "Net/SocketAddress.hpp"

#include <cstddef>
#include <cstdint>

namespace Arena::Net
{
	class UdpSocket
	{
	public:
		UdpSocket();
		~UdpSocket();

		UdpSocket(const UdpSocket&) = delete;
		UdpSocket& operator=(const UdpSocket&) = delete;
		UdpSocket(UdpSocket&& other) noexcept;
		UdpSocket& operator=(UdpSocket&& other) noexcept;
	public:
		bool Bind(const SocketAddress& address);
		void SetNonBlocking();
		int Fd() const;

		ssize_t SendTo(const std::uint8_t* data, std::size_t size, const SocketAddress& destination);
		ssize_t RecvFrom(std::uint8_t* buffer, std::size_t size, SocketAddress& source);

	private:
		int _fd;
	};
}
