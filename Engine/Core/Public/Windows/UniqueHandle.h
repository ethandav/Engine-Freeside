// Owns a Windows HANDLE that must be released with CloseHandle.
// Ownership is exclusive and transferable through move operations.
// Borrowed handles and pseudo-handles must never be adopted.
// An empty UniqueHandle always contains nullptr.
// An owning UniqueHandle contains a handle that the caller has transferred to it for eventual cleanup through CloseHandle.

#pragma once

#include <Windows.h>
#include <utility>

namespace FS::Windows
{
	class UniqueHandle
	{
	public:
		UniqueHandle() noexcept = default;
		explicit UniqueHandle(HANDLE handle) noexcept : m_handle(Normalize(handle)) {}
		~UniqueHandle() noexcept
		{
			Reset();
		}
		UniqueHandle(const UniqueHandle&) = delete;
		UniqueHandle& operator=(const UniqueHandle&) = delete;
		UniqueHandle(UniqueHandle&& other) noexcept : m_handle(other.Release()) {}
		UniqueHandle& operator=(UniqueHandle&& other) noexcept
		{
			if (this != &other)
			{
				Reset(other.Release());
			}
			return *this;
		}

		[[nodiscard]] HANDLE Get() const noexcept
		{
			return m_handle;
		}

		[[nodiscard]] bool IsValid() const noexcept
		{
			return m_handle != nullptr;
		}

		explicit operator bool() const noexcept
		{
			return IsValid();
		}

		[[nodiscard]] HANDLE Release() noexcept
		{
			return std::exchange(m_handle, nullptr);
		}

		void Reset(HANDLE handle = nullptr) noexcept
		{
			if (m_handle == handle)
			{
				return;
			}

			if (IsValid())
			{
				const DWORD lastError = GetLastError();
				CloseHandle(m_handle);
				SetLastError(lastError);
			}

			m_handle = Normalize(handle);
		}
	private:
		static HANDLE Normalize(HANDLE handle) noexcept
		{
			return handle == INVALID_HANDLE_VALUE ? nullptr : handle;
		}
	private:
		HANDLE m_handle = nullptr;
	};
}