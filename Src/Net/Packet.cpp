#include "Net/Packet.hpp"

namespace Arena::Net
{
	bool IsReliablePacket(PacketType type)
	{
		switch (type)
		{
		case PacketType::ClientHello:
		case PacketType::ServerChallenge:
		case PacketType::ClientJoin:
		case PacketType::ServerAccept:
		case PacketType::ServerError:
		case PacketType::ReliableAck:
			return true;
		default:
			return false;
		}
	}
}
