export module Boring32:Async.APCThread;
import std;
import :Win32;
import :Error;
import :Async.Win32Thread;
import :Async.Event;

export namespace Boring32::Async
{
	// See https://learn.microsoft.com/en-us/windows/win32/sync/asynchronous-procedure-calls
	class APCThread
	{
	public:
		using ApcFunctionSignature = Win32::PAPCFUNC;
		APCThread()
			: m_thread(std::move_only_function<auto()->unsigned>([this] { return Run(); }))
		{ }

		template<typename T, typename M>
		void QueueInstanceAPC(const T& instance, M member)
		{
			auto* arg = new InstanceMethod{
				.Instance = const_cast<T*>(&instance),
				.Method = member
			};

			QueueAPC(
				InternalAPC<T, M>,
				reinterpret_cast<Win32::ULONG_PTR>(arg)
			);
		}

		template<std::invocable T>
		void QueueAPC(const T& apc)
		{
			QueueAPC(
				InternalAPC<T>,
				reinterpret_cast<Win32::ULONG_PTR>(const_cast<T*>(&apc))
			);
		}

		template<std::invocable T>
		void QueueAPC(T&& apc)
		{
			QueueAPC(
				InternalHeapAPC<T>,
				reinterpret_cast<Win32::ULONG_PTR>(new T(std::move(apc)))
			);
		}

		void QueueAPC(ApcFunctionSignature apc, Win32::ULONG_PTR arg)
		{
			if (not this->m_thread.GetHandle())
				throw Error::Boring32Error{ "No thread handle found. Either the thread hasn't been started or has been Close()d." };
			if (not Win32::QueueUserAPC(apc, m_thread.GetHandle(), arg))
				throw Error::Win32Error{ Win32::GetLastError(), "QueueUserAPC() failed" };
		}

		auto SignalToExit()
		{
			m_wait.Signal();
		}

		void Start()
		{
			m_thread.Start();
		}

		auto Join(Win32::DWORD joinTime = Win32::Infinite) -> bool
		{
			return m_thread.Join(joinTime);
		}

		[[nodiscard]]
		auto IsRunning() const -> bool
		{
			return m_thread.GetHandle() != nullptr;
		}

		[[nodiscard]]
		auto GetExitCode() const -> Win32::DWORD
		{
			return m_thread.GetExitCode();
		}

	protected:
		auto Run() -> unsigned
		{
			while (true)
			{
				// Do an alertable wait
				auto waitResult = Win32::WaitForSingleObjectEx(
					m_wait.GetHandle(),
					Win32::Infinite,
					true
				);

				// This is our signal to exit
				if (waitResult == Win32::WaitObject0)
					return 0;
				// Results other than WAIT_IO_COMPLETION are unexpected
				if (waitResult != Win32::WaitIoCompletion)
				{
					std::wcerr << std::format(L"Unexpected WaitForSingleObjectEx(): {}", waitResult);
					return waitResult;
				}
			}
				
			return 0;
		}

		template<std::invocable T>
		static void InternalAPC(Win32::ULONG_PTR arg)
		{
			const T& apc = *reinterpret_cast<T*>(arg);
			apc();
		}

		template<std::invocable T>
		static void InternalHeapAPC(Win32::ULONG_PTR arg)
		{
			if (not arg)
				return;
			// ensure we delete the heap allocation after invoking the APC in an exception-safe way
			auto apc = std::unique_ptr<T>{ reinterpret_cast<T*>(arg) };
			(*apc)();
		}

		template<typename T, typename M>
		struct InstanceMethod
		{
			T* Instance;
			M Method;
		};

		template<typename T, typename M>
		static void InternalAPC(Win32::ULONG_PTR arg)
		{
			if (not arg)
				return;
			// ensure we delete the heap allocation after invoking the APC in an exception-safe way
			auto apc = std::unique_ptr<InstanceMethod<T, M>>{ reinterpret_cast<InstanceMethod<T, M>*>(arg) };
			//(apc->Instance.*apc->Method)();
			std::invoke(apc->Method, apc->Instance);
		}

		Win32Thread m_thread;
		ManualResetEvent m_wait{ EventCreate{} };
	};
}
