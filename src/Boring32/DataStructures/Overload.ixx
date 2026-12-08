export module Boring32:DataStructures.Overload;

export namespace Boring32::DataStructures
{
	template<typename... Ts>
	struct Overload : Ts...
	{
		using Ts::operator()...;
	};
}