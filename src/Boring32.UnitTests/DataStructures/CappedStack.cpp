#include "pch.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
import Boring32;

namespace DataStructures
{
	TEST_CLASS(CappedStack)
	{
		TEST_METHOD(TestInvalidSizeConstructor)
		{
			Assert::ExpectException<Boring32::Error::Boring32Error>(
				[] -> void
				{
					auto stack = Boring32::DataStructures::CappedStack<int>{ 0, true };
				});
		}

		TEST_METHOD(TestInvalidPop)
		{
			Assert::ExpectException<Boring32::Error::Boring32Error>(
				[] -> void
				{
					auto stack = Boring32::DataStructures::CappedStack<int>{ 5, true };
					auto dummy = stack.Pop();
				});
		}
	};
}