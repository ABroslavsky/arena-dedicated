#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace Arena::Memory
{
	template <typename T, std::size_t Capacity> class ObjectPool
	{
	public:
		ObjectPool()
		{
			for (std::size_t i = 0; i < Capacity; ++i)
			{
				_freeIndices[i] = static_cast<std::uint32_t>(Capacity - 1 - i);
			}
			_freeCount = Capacity;
		}
	public:
		template <typename... Args> T* Allocate(Args&&... args)
		{
			if (_freeCount == 0)
			{
				return nullptr;
			}
			--_freeCount;
			const std::uint32_t index = _freeIndices[_freeCount];
			_slots[index].emplace(std::forward<Args>(args)...);
			_active[index] = true;
			return &_slots[index].value();
		}

		void Free(T* object)
		{
			if (object == nullptr)
			{
				return;
			}
			for (std::size_t index = 0; index < Capacity; ++index)
			{
				if (!_active[index] || !_slots[index].has_value())
				{
					continue;
				}
				if (&_slots[index].value() != object)
				{
					continue;
				}
				_slots[index].reset();
				_active[index] = false;
				_freeIndices[_freeCount] = static_cast<std::uint32_t>(index);
				++_freeCount;
				return;
			}
		}

		std::size_t Available() const
		{
			return _freeCount;
		}

		std::size_t Used() const
		{
			return Capacity - _freeCount;
		}

		template <typename Func> void ForEachActive(Func&& func)
		{
			for (std::size_t i = 0; i < Capacity; ++i)
			{
				if (_active[i] && _slots[i].has_value())
				{
					func(*_slots[i], static_cast<std::uint32_t>(i));
				}
			}
		}

	private:
		std::array<std::optional<T>, Capacity> _slots{};
		std::array<bool, Capacity> _active{};
		std::array<std::uint32_t, Capacity> _freeIndices{};
		std::size_t _freeCount = 0;
	};
}
