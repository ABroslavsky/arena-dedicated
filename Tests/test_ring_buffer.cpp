#include "Memory/RingBuffer.hpp"

#include <cassert>
#include <iostream>

using Arena::Memory::RingBuffer;

int main()
{
	RingBuffer<int, 3> buffer;
	assert(buffer.Empty());
	assert(buffer.Push(1));
	assert(buffer.Push(2));
	assert(buffer.Size() == 2);
	auto first = buffer.Pop();
	assert(first.has_value());
	assert(first.value() == 1);
	assert(buffer.Push(3));
	assert(buffer.Push(4));
	assert(buffer.Full());
	assert(!buffer.Push(5));
	buffer.Clear();
	assert(buffer.Empty());
	std::cout << "test_ring_buffer passed\n";
	return 0;
}
