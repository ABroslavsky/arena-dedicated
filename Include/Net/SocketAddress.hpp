#pragma once

#include <cstdint>
#include <netinet/in.h>
#include <string>

namespace Arena::Net
{
	class SocketAddress
	{
	public:
		SocketAddress();
		explicit SocketAddress(const sockaddr_in& address);

		static SocketAddress FromIpv4Port(const std::string& host, std::uint16_t port);
		static SocketAddress AnyIpv4(std::uint16_t port);

		const sockaddr* Data() const;
		socklen_t Size() const;
		sockaddr_in& Native();
		const sockaddr_in& Native() const;

		std::string ToString() const;
		std::uint16_t Port() const;

	private:
		sockaddr_in _address{};
	};
}
