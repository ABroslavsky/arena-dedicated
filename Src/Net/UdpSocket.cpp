#include "Net/UdpSocket.hpp"

#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

namespace Arena::Net
{
	UdpSocket::UdpSocket()
	: _fd(-1)
	{
		_fd = ::socket(AF_INET, SOCK_DGRAM, 0);
	}

	UdpSocket::~UdpSocket()
	{
		if (_fd >= 0)
		{
			::close(_fd);
		}
	}

	UdpSocket::UdpSocket(UdpSocket&& other) noexcept
	: _fd(other._fd)
	{
		other._fd = -1;
	}

	UdpSocket& UdpSocket::operator=(UdpSocket&& other) noexcept
	{
		if (this != &other)
		{
			if (_fd >= 0)
			{
				::close(_fd);
			}
			_fd = other._fd;
			other._fd = -1;
		}
		return *this;
	}

	bool UdpSocket::Bind(const SocketAddress& address)
	{
		if (_fd < 0)
		{
			return false;
		}
		return ::bind(_fd, address.Data(), address.Size()) == 0;
	}

	void UdpSocket::SetNonBlocking()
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

	int UdpSocket::Fd() const
	{
		return _fd;
	}

	ssize_t UdpSocket::SendTo(const std::uint8_t* data, std::size_t size, const SocketAddress& destination)
	{
		if (_fd < 0)
		{
			return -1;
		}
		return ::sendto(_fd, data, size, 0, destination.Data(), destination.Size());
	}

	ssize_t UdpSocket::RecvFrom(std::uint8_t* buffer, std::size_t size, SocketAddress& source)
	{
		if (_fd < 0)
		{
			return -1;
		}
		socklen_t address_size = source.Size();
		return ::recvfrom(_fd, buffer, size, 0, const_cast<sockaddr*>(source.Data()), &address_size);
	}
}
