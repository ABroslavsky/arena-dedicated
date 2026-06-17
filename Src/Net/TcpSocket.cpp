#include "Net/TcpSocket.hpp"

#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

namespace Arena::Net
{
	TcpSocket::TcpSocket()
	: _fd(-1)
	{
		_fd = ::socket(AF_INET, SOCK_STREAM, 0);
	}

	TcpSocket::TcpSocket(int fd)
	: _fd(fd)
	{}

	TcpSocket::~TcpSocket()
	{
		Close();
	}

	TcpSocket::TcpSocket(TcpSocket&& other) noexcept
	: _fd(other._fd)
	{
		other._fd = -1;
	}

	TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept
	{
		if (this != &other)
		{
			Close();
			_fd = other._fd;
			other._fd = -1;
		}
		return *this;
	}

	bool TcpSocket::Bind(const SocketAddress& address)
	{
		if (_fd < 0)
		{
			return false;
		}
		const int reuse = 1;
		setsockopt(_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
		return ::bind(_fd, address.Data(), address.Size()) == 0;
	}

	bool TcpSocket::Listen(int backlog)
	{
		if (_fd < 0)
		{
			return false;
		}
		return ::listen(_fd, backlog) == 0;
	}

	bool TcpSocket::Connect(const SocketAddress& address)
	{
		if (_fd < 0)
		{
			return false;
		}
		return ::connect(_fd, address.Data(), address.Size()) == 0;
	}

	bool TcpSocket::Accept(TcpSocket& client, SocketAddress& client_address)
	{
		if (_fd < 0)
		{
			return false;
		}
		socklen_t address_size = client_address.Size();
		const int accepted = ::accept(_fd, const_cast<sockaddr*>(client_address.Data()), &address_size);
		if (accepted < 0)
		{
			return false;
		}
		client = TcpSocket(accepted);
		return true;
	}

	void TcpSocket::SetNonBlocking()
	{
		if (_fd < 0)
		{
			return;
		}
		const int flags = fcntl(_fd, F_GETFL, 0);
		if (flags >= 0)
		{
			fcntl(_fd, F_SETFL, flags | O_NONBLOCK);
		}
	}

	int TcpSocket::Fd() const
	{
		return _fd;
	}

	void TcpSocket::Close()
	{
		if (_fd >= 0)
		{
			::close(_fd);
			_fd = -1;
		}
	}

	ssize_t TcpSocket::Send(const std::uint8_t* data, std::size_t size)
	{
		if (_fd < 0)
		{
			return -1;
		}
		return ::send(_fd, data, size, 0);
	}

	ssize_t TcpSocket::Recv(std::uint8_t* buffer, std::size_t size)
	{
		if (_fd < 0)
		{
			return -1;
		}
		return ::recv(_fd, buffer, size, 0);
	}
}
