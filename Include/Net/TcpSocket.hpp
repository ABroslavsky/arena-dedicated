#pragma once

#include "Net/SocketAddress.hpp"

#include <cstddef>
#include <cstdint>

namespace Arena::Net
{
	class TcpSocket
	{
	public:
		TcpSocket();
		explicit TcpSocket(int fd);
		~TcpSocket();

		TcpSocket(const TcpSocket&) = delete;
		TcpSocket& operator=(const TcpSocket&) = delete;
		TcpSocket(TcpSocket&& other) noexcept;
		TcpSocket& operator=(TcpSocket&& other) noexcept;
	public:
		bool Bind(const SocketAddress& address);
		bool Listen(int backlog);
		bool Connect(const SocketAddress& address);
		bool Accept(TcpSocket& client, SocketAddress& client_address);
		void SetNonBlocking();
		int Fd() const;
		void Close();

		ssize_t Send(const std::uint8_t* data, std::size_t size);
		ssize_t Recv(std::uint8_t* buffer, std::size_t size);

	private:
		int _fd;
	};
}
