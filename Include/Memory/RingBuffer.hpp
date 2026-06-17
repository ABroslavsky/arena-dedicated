#pragma once

#include <array>
#include <cstddef>
#include <optional>

namespace Arena::Memory
{
	template <typename T, std::size_t Capacity> class RingBuffer
	{
	public:
		RingBuffer() = default;

		bool Push(const T& value)
		{
			if (Full())
			{
				return false;
			}
			_storage[(_head + _size) % Capacity] = value;
			++_size;
			return true;
		}

		std::optional<T> Pop()
		{
			if (Empty())
			{
				return std::nullopt;
			}
			T value = _storage[_head];
			_head = (_head + 1) % Capacity;
			--_size;
			return value;
		}

		bool Empty() const
		{
			return _size == 0;
		}

		bool Full() const
		{
			return _size == Capacity;
		}

		std::size_t Size() const
		{
			return _size;
		}

		void Clear()
		{
			_head = 0;
			_size = 0;
		}

	private:
		std::array<T, Capacity> _storage{};
		std::size_t _head = 0;
		std::size_t _size = 0;
	};

}
