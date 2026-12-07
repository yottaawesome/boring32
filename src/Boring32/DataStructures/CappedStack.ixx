export module Boring32:DataStructures.CappedStack;
import std;
import :Error;

export namespace Boring32::DataStructures
{
	template<typename T, typename TContainer = std::deque<T>>
	struct CappedStack final
	{
		constexpr CappedStack(size_t maxSize, bool uniqueOnly)
		:	m_maxSize(maxSize),
			m_uniqueOnly(uniqueOnly)
		{
			if (m_maxSize == 0)
				throw Error::Boring32Error{ "maxSize is 0" };
		}

		constexpr auto Push(const T value) -> CappedStack&
		{
			if (m_stack.empty())
			{
				m_stack.push_back(value);
				return *this;
			}
			if (m_uniqueOnly && value == m_stack.back())
				return *this;
			if (m_stack.size() == m_maxSize)
				PopFront();
				
			m_stack.push_back(value);
				
			return *this;
		}

		constexpr void PopFront()
		{
			if (m_stack.empty())
				return;
			if constexpr (requires (T t) { t.pop_front(); })
				m_stack.pop_front();
			else
				m_stack.erase(m_stack.begin());
		}

		[[nodiscard]]
		constexpr auto Pop() -> T
		{
			if (m_stack.empty())
				throw Error::Boring32Error{ "Cannot pop empty stack" };
			T value = m_stack.back();
			m_stack.pop_back();
			return value;
		}

		[[nodiscard]]
		constexpr auto TryPop() noexcept -> std::optional<T>
		{
			if (m_stack.empty())
				return std::nullopt;
			return Pop();
		}

		constexpr auto PopLeaveOne() noexcept -> bool
		{
			if (m_stack.size() < 2)
				return false;
			Pop();
			return true;
		}

		constexpr auto PopLeaveOne(T& value) noexcept -> bool
		{
			if (m_stack.size() < 2)
				return false;
			return Pop(value);
		}

		[[nodiscard]]
		constexpr auto GetFirst() -> T
		{
			if (m_stack.empty())
				throw Error::Boring32Error{ "Cannot get from empty stack" };
			return m_stack.front();
		}

		[[nodiscard]]
		constexpr auto GetCurrent() -> T
		{
			if (m_stack.empty())
				throw Error::Boring32Error{ "Cannot get from empty stack" };
			return m_stack.back();
		}

		[[nodiscard]]
		constexpr auto GetFromBack(const size_t backIndex) -> T
		{
			if (m_stack.empty())
				throw Error::Boring32Error{ "Cannot get from empty stack" };
			if((backIndex+1) >= m_stack.size())
				throw Error::Boring32Error{ "Invalid index" };
			return m_stack.at(m_stack.size()-1-backIndex);
		}

		[[nodiscard]]
		constexpr auto GetContainer() const noexcept -> const TContainer&
		{
			return m_stack;
		}

		[[nodiscard]]
		constexpr auto operator==(const T val) const -> bool
		{
			if (m_stack.empty())
				return false;
			return m_stack.back() == val;
		}

		constexpr auto operator=(const T val) -> CappedStack&
		{
			return Push(val);
		}

		[[nodiscard]]
		constexpr auto operator[](const size_t index) const -> T
		{
			if (m_stack.empty())
				throw Error::Boring32Error{ "Stack is empty" };
			return m_stack[index];
		}

		[[nodiscard]]
		constexpr auto GetMaxSize() const noexcept -> size_t
		{
			return m_maxSize;
		}

		[[nodiscard]]
		constexpr auto GetSize() const noexcept -> size_t
		{
			return m_stack.size();
		}

		[[nodiscard]]
		constexpr auto IsEmpty() const noexcept -> bool
		{
			return m_stack.empty();
		}

		[[nodiscard]]
		constexpr auto AddsUniqueOnly() const noexcept -> bool
		{
			return m_uniqueOnly;
		}

	private:
		size_t m_maxSize = 0;
		TContainer m_stack;
		bool m_uniqueOnly = false;
	};
}

static_assert(
	[] consteval -> bool
	{
		using TestStack = Boring32::DataStructures::CappedStack<int, std::vector<int>>;
		{
			// Test constructor
			auto stack = TestStack{ 5, false };
			if (stack.GetMaxSize() != 5)
				throw "GetMaxSize() expected to be 5";
			if (stack.AddsUniqueOnly())
				throw "AddsUniqueOnly() expected to be true.";
		}

		// Test assign push
		{
			auto stack = TestStack{ 5, false };
			for (int i = 0; i < 5; i++)
				stack = i;
			if (stack.GetMaxSize() != 5)
				throw "GetMaxSize() expected to be 5";
			for (int i = 0; i < 5; i++)
				if (stack[i] != i)
					throw "Stack value did not match expected value.";
		}

		// Test assign unique push
		{
			auto stack = TestStack{ 5, true };
			for (int i = 0; i < 5; i++)
				stack = 1;
			if (stack.GetSize() != 1)
				throw "Stack size did not match expected value.";
			if (stack[0] != 1)
				throw "Stack value [0] did not match expected value.";
		}

		// Test assign pop
		{
			auto stack = TestStack{ 5, true };
			for (int i = 0; i < 5; i++)
				stack = i;
			if (stack.Pop() != 4)
				throw "Pop() returned unexpected value";
			if (stack.GetSize() != 4)
				throw "GetSize() returned unexpected value";
			for (int i = 0; i < 4; i++)
				if (stack[i] != i)
					throw "stack returned unexpected value.";
		}

		// Test assign pop 2
		{
			auto stack = TestStack{ 5, true };
			for (int i = 0; i < 5; i++)
				stack = i;
			auto i = std::optional<int>{};
			if (not (i = stack.TryPop()))
				throw "Pop() expected to return true.";
			if (i != 4)
				throw "i was expected to be 4.";
			if (stack.GetSize() != 4)
				throw "GetSize() was expected to be 4.";

			for (int i = 0; i < 4; i++)
				if(stack[i] != i)
					throw "stack returned an unexpected value.";
		}

		// Test assign equality
		{
			auto stack = TestStack{ 5, true };
			for (int i = 0; i < 5; i++)
				stack = i;
			if (stack != 4)
				throw "Expected stack to be 4.";
		}

		return true;
	}()
);