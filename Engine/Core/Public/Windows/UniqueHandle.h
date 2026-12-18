#pragma once

#include <Windows.h>
#include <utility>

namespace FS::Windows
{
	class UniqueHandle
	{
	public:
		UniqueHandle() noexcept = default;
		explicit UniqueHandle(HANDLE handle) noexcept : m_handle(handle) {}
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

		[[nodiscard]]
		HANDLE Get() const noexcept
		{
			return m_handle;
		}

		[[nodiscard]]
		bool IsValid() const noexcept
		{
			return m_handle != nullptr && m_handle != INVALID_HANDLE_VALUE;
		}

		explicit operator bool() const noexcept
		{
			return IsValid();
		}

		[[nodiscard]]
		HANDLE Release() noexcept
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
				CloseHandle(m_handle);
			}

			m_handle = handle;
		}
	private:
		HANDLE m_handle = nullptr;
	};
}