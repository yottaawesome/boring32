export module Boring32:DataStructures.StaticTester;
import std;

export namespace Boring32::DataStructures
{
	template<typename...TFn>
	struct StaticTester
	{
		std::tuple<TFn...> Functions;
		consteval StaticTester(TFn&&...fn)
			: Functions(std::forward<decltype(fn)>(fn)...)
		{}

		[[nodiscard]]
		consteval operator bool() const noexcept
		{
			return (
				[this]<std::size_t...Is>(std::index_sequence<Is...>)
			{
				return ((std::get<Is>(Functions)() and ...));
			}(std::index_sequence_for<TFn...>{}));
		}
	};
}