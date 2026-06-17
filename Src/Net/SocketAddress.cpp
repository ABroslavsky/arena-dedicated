#include "Net/SocketAddress.hpp"

#include <arpa/inet.h>
#include <cstring>
#include <netdb.h>
#include <sstream>
#include <unistd.h>

namespace Arena::Net
{
	SocketAddress::SocketAddress()
	{
		std::memset(&_address, 0, sizeof(_address));
		_address.sin_family = AF_INET;
	}

	SocketAddress::SocketAddress(const sockaddr_in& address)
	: _address(address)
	{}

	SocketAddress SocketAddress::FromIpv4Port(const std::string& host, std::uint16_t port)
	{
		SocketAddress address;
		address._address.sin_family = AF_INET;
		address._address.sin_port = htons(port);
		if (inet_pton(AF_INET, host.c_str(), &address._address.sin_addr) != 1)
		{
			addrinfo hints{};
			hints.ai_family = AF_INET;
			hints.ai_socktype = SOCK_DGRAM;
			addrinfo* result = nullptr;
			if (getaddrinfo(host.c_str(), nullptr, &hints, &result) == 0 && result != nullptr)
			{
				const auto* resolved = reinterpret_cast<sockaddr_in*>(result->ai_addr);
				address._address.sin_addr = resolved->sin_addr;
				freeaddrinfo(result);
			}
		}
		return address;
	}

	SocketAddress SocketAddress::AnyIpv4(std::uint16_t port)
	{
		SocketAddress address;
		address._address.sin_family = AF_INET;
		address._address.sin_port = htons(port);
		address._address.sin_addr.s_addr = htonl(INADDR_ANY);
		return address;
	}

	const sockaddr* SocketAddress::Data() const
	{
		return reinterpret_cast<const sockaddr*>(&_address);
	}

	socklen_t SocketAddress::Size() const
	{
		return sizeof(_address);
	}

	sockaddr_in& SocketAddress::Native()
	{
		return _address;
	}

	const sockaddr_in& SocketAddress::Native() const
	{
		return _address;
	}

	std::string SocketAddress::ToString() const
	{
		char buffer[INET_ADDRSTRLEN] = {};
		inet_ntop(AF_INET, &_address.sin_addr, buffer, sizeof(buffer));
		std::ostringstream output;
		output << buffer << ':' << ntohs(_address.sin_port);
		return output.str();
	}

	std::uint16_t SocketAddress::Port() const
	{
		return ntohs(_address.sin_port);
	}
}
