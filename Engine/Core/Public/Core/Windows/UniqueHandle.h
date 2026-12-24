// Owns a Windows HANDLE that must be released with CloseHandle.
// Ownership is exclusive and transferable through move operations.
// Borrowed handles and pseudo-handles must never be adopted.
// An empty UniqueHandle always contains nullptr.
// An owning UniqueHandle contains a handle that the caller has transferred to it for eventual cleanup through CloseHandle.

#pragma once

#include <Windows.h>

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

		[[nodiscard]] HANDLE Get() const noexcept;

		[[nodiscard]] bool IsValid() const noexcept;

		explicit operator bool() const noexcept
		{
			return IsValid();
		}

		[[nodiscard]] HANDLE Release() noexcept;

		void Reset(HANDLE handle = nullptr) noexcept;
	private:
		static HANDLE Normalize(HANDLE handle) noexcept;
	private:
		HANDLE m_handle = nullptr;
	};
}