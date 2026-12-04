export module Boring32:Async.Event;
import std;
import :Win32;
import :Raii;
import :Error;
import :Concepts;

export namespace Boring32::Async
{
	struct EventCreate
	{
		bool IsSignaled = false;
		bool IsInheritable = false;
		std::optional<std::wstring> Name = std::nullopt;
	};
	struct EventOpen
	{
		std::wstring Name;
		Win32::DWORD DesiredAccess = Win32::Synchronize;
		bool IsInheritable = false;
	};

	/// Encapsulates a Win32 Event synchronization object.
	template<bool VIsManualReset = false>
	class Event final
	{
	public:
		Event(const Event& other) = delete;
		auto operator=(const Event& other) -> Event& = delete;
		Event(Event&& other) noexcept = default;
		auto operator=(Event&& other) noexcept -> Event& = default;

		// Custom constructors

		//	Constructor for a named or anonymous Event object.
		Event(const EventCreate& create = {})
			: m_name{ create.Name }
		{
			InternalCreate(create.IsSignaled, create.IsInheritable);
		}

		Event(const EventOpen& open) 
			: m_name{ open.Name }
		{
			if (not m_name or m_name->empty())
				throw Error::Boring32Error{ "Name of event to open cannot be empty" };

			m_event = Win32::OpenEventW(open.DesiredAccess, open.IsInheritable, m_name->c_str());
			if (not m_event)
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to create or open event" };
		}

		constexpr operator Win32::HANDLE() const noexcept
		{
			return *m_event;
		}

		constexpr operator bool() const noexcept
		{
			return m_event != nullptr;
		}

		void Signal()
		{
			if (not m_event)
				throw Error::Boring32Error{ "No Event to signal" };
			if (not Win32::SetEvent(m_event.GetHandle()))
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to signal event" };
		}

		auto TrySignal() noexcept -> std::expected<void, std::string>
		try
		{
			Signal();
			return {};
		}
		catch (const std::exception& ex)
		{
			return std::unexpected(ex.what());
		}

		void Reset() requires VIsManualReset
		{
			if (not m_event)
				return;
			if (not Win32::ResetEvent(m_event.GetHandle()))
				throw Error::Win32Error{ Win32::GetLastError(), "ResetEvent() failed" };
		}

		auto TryReset() noexcept -> std::expected<void, std::string> 
			requires VIsManualReset
		try
		{
			Reset();
			return {};
		}
		catch (const std::exception& ex)
		{
			return std::unexpected(ex.what());
		}

		void WaitOnEvent() const
		{
			if (not m_event)
				throw Error::Boring32Error{ "No Event to wait on" };

			auto status = static_cast<Win32::WaitResult>(
				Win32::WaitForSingleObject(m_event.GetHandle(), Win32::Infinite));
			if (status == Win32::WaitResult::Failed)
				throw Error::Win32Error{Win32::GetLastError(), "WaitForSingleObject failed"};
			if (status == Win32::WaitResult::Abandoned)
				throw Error::Boring32Error{ "The wait was abandoned" };
		}

		[[nodiscard]]
		auto WaitOnEvent(Win32::DWORD millis, bool interruptible) const -> bool
		{
			return WaitOnEvent(std::chrono::milliseconds(millis), interruptible);
		}

		[[nodiscard]]
		auto WaitOnEvent(Concepts::Duration auto&& time, bool alertable) const -> bool
		{
			using std::chrono::duration_cast;
			using std::chrono::milliseconds;

			if (not m_event)
				throw Error::Boring32Error{ "No Event to wait on" };

			auto millis = static_cast<unsigned long>(duration_cast<milliseconds>(time).count());
			switch (Win32::WaitResult status = static_cast<Win32::WaitResult>(Win32::WaitForSingleObjectEx(m_event.GetHandle(), millis, alertable)))
			{
				case Win32::WaitResult::Success: 
					return true;
				case Win32::WaitResult::Timeout: 
					return false;
				case Win32::WaitResult::Abandoned:
					throw Error::Boring32Error{ "The wait was abandoned" };
				case Win32::WaitResult::Failed: 
					throw Error::Win32Error{ Win32::GetLastError(), "WaitForSingleObject() failed" };
			}
			return false;
		}

		[[nodiscard]]
		auto TryWaitOnEvent(
			Concepts::Duration auto&& time, 
			bool alertable 
		) const noexcept -> bool
		try
		{
			//https://codeyarns.com/tech/2018-08-22-how-to-get-function-name-in-c.html
			WaitOnEvent(time, alertable);
			return true;
		}
		catch (const std::exception& ex)
		{
			return false;
		}

		[[nodiscard]]
		constexpr auto Detach() noexcept -> Win32::HANDLE
		{
			return m_event.Detach();
		}

		[[nodiscard]]
		constexpr auto GetHandle() const noexcept -> Win32::HANDLE
		{
			return m_event.GetHandle();
		}

		constexpr void Close()
		{
			m_event = nullptr;
		}

		[[nodiscard]]
		constexpr auto GetName() const noexcept -> std::optional<std::wstring>
		{
			return m_name.has_value() ? m_name : std::nullopt;
		}

		[[nodiscard]]
		constexpr auto IsManualReset() const noexcept -> bool
		{
			return VIsManualReset;
		}

		[[nodiscard]]
		auto IsSignalled() const -> bool
		{
			return WaitOnEvent(std::chrono::milliseconds{ 0 }, false);
		}

	private:
		void InternalCreate(bool isSignaled, bool isInheritable)
		{
			m_event = Win32::CreateEventW(
				nullptr,			// security attributes
				VIsManualReset,	// manual reset event
				isSignaled,			// is initially signalled
				m_name and not m_name->empty() ? m_name->c_str() : nullptr // name
			);
			if (not m_event)
				throw Error::Win32Error{ Win32::GetLastError(), "Failed to create or open event" };
			m_event.SetInheritability(isInheritable);
		}

		RAII::UniqueHandle m_event;
		std::optional<std::wstring> m_name;
	};

	template<typename T> 
	struct IsAnyEventT : std::false_type {};
	template<bool VIsManualReset> 
	struct IsAnyEventT<Event<VIsManualReset>> : std::true_type {};
	template<typename T>
	constexpr bool IsAnyEventV = IsAnyEventT<T>::value;
	template<typename T>
	concept AnyEvent = IsAnyEventV<T>;

	using ManualResetEvent = Event<true>;
	using AutoResetEvent = Event<false>;
}