export module Boring32:Strings.FixedString;
import std;
import :Concepts;
import :StaticTest;

export namespace Boring32::Strings
{
	// See https://dev.to/sgf4/strings-as-template-parameters-c20-4joh
	template<typename TTypeToCheck>
	concept ValidCharType = Concepts::OneOf<TTypeToCheck, char, wchar_t>;

	template <ValidCharType TChar, size_t N>
	struct FixedString
	{
		using CharType = TChar;
		using String = std::basic_string<TChar>;
		using View = std::basic_string_view<TChar>;

		TChar Buffer[N]{};

		constexpr FixedString() noexcept = default;

		constexpr FixedString(const TChar(&arg)[N]) noexcept
		{
			std::copy_n(arg, N, Buffer);
			// This also works
			//for (unsigned i = 0; i < N; i++)
			//	Buffer[i] = arg[i];
		}

		// There's a consteval bug in the compiler.
		// See https://developercommunity.visualstudio.com/t/consteval-function-unexpectedly-returns/10501040
		[[nodiscard]]
		constexpr operator const TChar*() const noexcept
		{
			return Buffer;
		}

		[[nodiscard]]
		constexpr auto ToView() const noexcept -> View
		{
			return { Buffer };
		}

		[[nodiscard]]
		constexpr operator View() const noexcept
		{
			return { Buffer };
		}

		[[nodiscard]]
		constexpr auto ToString() const noexcept -> String
		{
			return { Buffer };
		}

		template<size_t M>
		[[nodiscard]]
		constexpr auto operator==(const TChar(&str)[M]) const noexcept -> bool
		{
			return false;
		}

		[[nodiscard]]
		constexpr auto operator==(const TChar(&str)[N]) const noexcept -> bool
		{
			return std::equal(str, str + N, Buffer);
		}

		[[nodiscard]]
		constexpr auto operator==(const FixedString<TChar, N> str) const noexcept -> bool
		{
			return std::equal(str.Buffer, str.Buffer + N, Buffer);
		}

		[[nodiscard]]
		constexpr auto size() const noexcept -> size_t { return N-1; }

		template<ValidCharType TChar, std::size_t N2>
		[[nodiscard]]
		constexpr auto operator==(const FixedString<TChar, N2> s) const noexcept -> bool
		{
			return false;
		}

		template<std::size_t N2>
		[[nodiscard]]
		constexpr auto operator+(const FixedString<TChar, N2>& str) -> FixedString<TChar, N + N2 - 1>
		{
			TChar newchar[N + N2 - 1]{};
			std::copy_n(Buffer, N - 1, newchar);
			std::copy_n(str.Buffer, N2, newchar + N - 1);
			return newchar;
		}

		struct Iterator
		{
			const CharType* Buffer = nullptr;
			int Position = 0;
			constexpr auto operator++(this auto&& self) noexcept -> decltype(self)
			{ 
				self.Position++;
				return self; 
			}
			[[nodiscard]]
			constexpr auto operator*() const noexcept -> CharType
			{ 
				return Buffer[Position]; 
			}
			[[nodiscard]]
			constexpr auto operator!=(const Iterator& other) const noexcept -> bool 
			{ 
				return Position != other.Position; 
			}
		};

		[[nodiscard]]
		constexpr auto begin() const noexcept -> Iterator 
		{ 
			return Iterator{Buffer, 0}; 
		}
		
		[[nodiscard]]
		constexpr auto end() const noexcept -> Iterator 
		{ 
			return Iterator{Buffer, N - 1}; 
		}
	};
	template<size_t N>
	FixedString(char const (&)[N]) -> FixedString<char, N>;
	template<size_t N>
	FixedString(wchar_t const (&)[N]) -> FixedString<wchar_t, N>;

	template<ValidCharType TChar, std::size_t s1, std::size_t s2>
	[[nodiscard]]
	constexpr auto operator+(FixedString<TChar, s1> fs, const TChar(&str)[s2])
	{
		return fs + FixedString<TChar, s2>(str);
	}

	template<ValidCharType TChar, std::size_t s1, std::size_t s2>
	[[nodiscard]]
	constexpr auto operator+(const TChar(&str)[s2], FixedString<TChar, s1> fs)
	{
		return FixedString<s2>(str) + fs;
	}

	template<size_t N>
	using FixedStringW = FixedString<wchar_t, N>;
	template<size_t N>
	using FixedStringA = FixedString<char, N>;
}

namespace 
{
	using namespace Boring32::Strings;

	static_assert(Boring32::StaticTest::StaticTester{
		// Basic FixedString tests
		[] -> bool
		{
			auto fStr = FixedString{ "AAA" };
			if (fStr.size() != 3)
				throw "Expected FixedString to have size of 3";
			if (fStr != "AAA")
				throw "Expected FixedString to be equal to 'AAA'";

			auto view = fStr.ToView();
			if (view.size() != 3)
				throw "Expected FixedString view to have size of 3";
			if (view != "AAA")
				throw "Expected FixedString view to be equal to 'AAA'";

			auto string = fStr.ToString();
			if (string.size() != 3)
				throw "Expected FixedString string to have size of 3";
			if (string != "AAA")
				throw "Expected FixedString string to be equal to 'AAA'";

			return true;
		},
		// Operator+ and equality tests
		[] -> bool
		{
			auto a = FixedString{ "A" };
			auto b = FixedString{ "B" };
			auto c = a + b;
			if (c.size() != 2)
				throw "Expected FixedString to have size of 2";
			if (c != "AB")
				throw "Expected FixedString to be equal to 'AB'";

			return true;
		},
		// Iterator tests
		[] -> bool
		{
			auto fStr = FixedString{ "Hello, World!" };
			auto str = std::string{};
			for (auto c : fStr)
				str += c;
			if (str != "Hello, World!")
				throw "Expected FixedString to be equal to 'Hello, World!'";

			return true;
		}
	}, "FixedString static tests failed.");
}