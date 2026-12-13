export module Boring32:StaticTest;
import std;

export namespace Boring32::StaticTest
{
	// Pass in lambdas that accept no arguments and return a bool, then 
	// pass this into a static_assert. If any of the lambdas return false 
	// or throw, the static_assert will fail.
	template<std::invocable...TFn>
	struct StaticTester
	{
		std::tuple<TFn...> Functions;

		consteval StaticTester(TFn&&...fn) noexcept
			: Functions(std::forward<decltype(fn)>(fn)...)
		{}

		[[nodiscard]]
		consteval operator bool() const noexcept
		{
			return (std::invoke(std::get<TFn>(Functions)) and ...);
		}
	};
}