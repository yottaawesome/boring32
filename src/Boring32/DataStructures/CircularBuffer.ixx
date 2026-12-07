export module Boring32:DataStructures.CircularBuffer;
import std;

export namespace Boring32::DataStructures
{
	template<typename T, unsigned N>
	struct CircularBuffer
	{
		static_assert(N > 0, "CircularBuffer capacity must be greater than zero.");

		// Once full, adding a value replaces the oldest entry.
		constexpr auto Add(const T& value) -> void
		{
			if (IsFull())
			{
				*m_data[m_front] = value;
				m_front = GetIndex(1);
			}
			else
			{
				m_data[GetIndex(m_size)].emplace(value);
				++m_size;
			}
		}

		[[nodiscard]]
		constexpr auto PopFront() -> std::optional<T>
		{
			if (m_size == 0)
				return std::nullopt;

			auto value = std::move(m_data[m_front]);
			m_data[m_front].reset();
			m_front = GetIndex(1);
			--m_size;
			return value;
		}

		[[nodiscard]]
		constexpr auto PopBack() -> std::optional<T>
		{
			if (m_size == 0)
				return std::nullopt;

			auto& back = m_data[GetIndex(m_size - 1)];
			auto value = std::move(back);
			back.reset();
			--m_size;
			return value;
		}

		[[nodiscard]]
		constexpr auto IsFull() const noexcept -> bool
		{
			return m_size == N;
		}

		[[nodiscard]]
		constexpr auto GetAll() const -> std::vector<T>
		{
			auto result = std::vector<T>{};
			result.reserve(m_size);
			for (std::size_t i = 0; i < m_size; ++i)
				result.push_back(*m_data[GetIndex(i)]);
			return result;
		}

		constexpr auto Clear() noexcept -> void
		{
			for (std::size_t i = 0; i < m_size; ++i)
				m_data[GetIndex(i)].reset();
			m_front = 0;
			m_size = 0;
		}

	private:
		[[nodiscard]]
		constexpr auto GetIndex(std::size_t offset) const noexcept -> std::size_t
		{
			return (m_front + offset) % N;
		}

		std::array<std::optional<T>, N> m_data{};
		std::size_t m_front = 0;
		std::size_t m_size = 0;
	};
}

namespace
{
	static_assert(
		[] consteval -> bool
		{
			auto buffer = Boring32::DataStructures::CircularBuffer<int, 3>{};
			buffer.Add(1);
			buffer.Add(2);
			buffer.Add(3);
			if (not buffer.IsFull())
				throw "Buffer should be full";
			buffer.Add(4);
			auto all = buffer.GetAll();
			if (all.size() != 3)
				throw "Buffer size should be 3";
			if (all[0] != 2 || all[1] != 3 || all[2] != 4)
				throw "Buffer contents are incorrect";
			auto dummy = buffer.PopFront();
			all = buffer.GetAll();
			if (all.size() != 2)
				throw "Buffer size should be 2 after PopFront";
			if (all[0] != 3 || all[1] != 4)
				throw "Buffer contents are incorrect after PopFront";
			auto dummy2 = buffer.PopBack();
			all = buffer.GetAll();
			if (all.size() != 1)
				throw "Buffer size should be 1 after PopBack";
			if (all[0] != 3)
				throw "Buffer contents are incorrect after PopBack";
			buffer.Clear();
			if (not buffer.GetAll().empty())
				throw "Buffer should be empty after Clear";
			return true;
		}(), "CircularBuffer static tests failed"
	);
}
