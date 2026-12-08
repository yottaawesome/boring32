export module Boring32:DataStructures.StaticTypeSequence;
import std;
import :DataStructures.StaticTester;

export namespace Boring32::DataStructures
{
	template<typename...TTypes>
	struct TypeSequence
	{
		template<typename T>
		[[nodiscard]]
		static consteval auto Contains() noexcept -> bool
		{
			return (std::same_as<T, TTypes> or ...);
		}

		template<typename T>
		[[nodiscard]]
		static consteval auto Contains(T) noexcept -> bool
		{
			return (std::same_as<T, TTypes> or ...);
		}

		static constexpr auto ForEachType(auto&& fn) -> void
		{
			(fn.template operator() < TTypes > (), ...);
		}

		template<typename T>
		[[nodiscard]]
		static consteval auto IndexOf() noexcept -> std::size_t
		{
			static_assert((std::same_as<T, TTypes> or ...), "Type not found in TypeSequence");

			constexpr auto index =
				[] consteval -> std::size_t
				{
					auto i = std::size_t{};
					((std::same_as<T, TTypes> ? true : (++i, false)) or ...);
					return i;
				}();
			return index;
		}

		[[nodiscard]]
		static consteval auto size() noexcept -> std::size_t
		{
			return sizeof...(TTypes);
		}
	};
}

namespace
{
	using Seq = Boring32::DataStructures::TypeSequence<int, double, char>;

	static_assert(Boring32::DataStructures::StaticTester{
		//
		// Contains() tests
		[] -> bool
		{
			if (not Seq::Contains<int>())
				throw "Expected TypeSequence to contain int";
			if (not Seq::Contains(int{}))
				throw "Expected TypeSequence to contain int";

			if (not Seq::Contains<double>())
				throw "Expected TypeSequence to contain double";
			if (not Seq::Contains(double{}))
				throw "Expected TypeSequence to contain double";

			if (not Seq::Contains<char>())
				throw "Expected TypeSequence to contain char";
			if (not Seq::Contains(char{}))
				throw "Expected TypeSequence to contain char";

			if (Seq::Contains<float>())
				throw "Expected TypeSequence to not contain float";
			if (Seq::Contains(float{}))
				throw "Expected TypeSequence to not contain float";

			return true;
		},

		//
		// ForEachType() tests
		[] -> bool
		{
			auto ran = int{};
			Seq::ForEachType(
				[&ran]<typename T>
				{
					if constexpr (std::same_as<T, int>)
						ran++;
					else if constexpr (std::same_as<T, double>)
						ran++;
					else if constexpr (std::same_as<T, char>)
						ran++;
					else
						throw "Unexpected type";
				});
			if (ran != 3)
				throw "Expected TypeSequence to have 3 types";
			return true;
		},

		//
		// IndexOf() tests
		[] -> bool
		{
			if (Seq::IndexOf<int>() != 0)
				throw "Expected TypeSequence to have index of int be 0";
			if (Seq::IndexOf<double>() != 1)
				throw "Expected TypeSequence to have index of double be 1";
			if (Seq::IndexOf<char>() != 2)
				throw "Expected TypeSequence to have index of char be 2";
			return true;
		},

		//
		// Size() tests
		[] -> bool
		{
			if (Seq::size() != 3)
				throw "Expected TypeSequence to have size of 3";
			return true;
		}
		}, "TypeSequence static assertion tests failed");
}