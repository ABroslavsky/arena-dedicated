#include "Memory/ObjectPool.hpp"

#include <cassert>
#include <iostream>

using Arena::Memory::ObjectPool;

struct TestObject
{
	int value;
	explicit TestObject(int v)
	: value(v)
	{}
};

int main()
{
	ObjectPool<TestObject, 2> pool;
	assert(pool.Available() == 2);
	TestObject* first = pool.Allocate(10);
	assert(first != nullptr);
	assert(first->value == 10);
	TestObject* second = pool.Allocate(20);
	assert(second != nullptr);
	TestObject* third = pool.Allocate(30);
	assert(third == nullptr);
	pool.Free(first);
	assert(pool.Available() == 1);
	TestObject* reused = pool.Allocate(40);
	assert(reused != nullptr);
	assert(reused->value == 40);
	std::cout << "test_object_pool passed\n";
	return 0;
}
