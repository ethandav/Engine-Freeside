#include "Core/Windows/UniqueHandle.h"

#include <utility>

namespace FS::Windows
{
    UniqueHandle::~UniqueHandle() noexcept
    {
        Reset();
    }

    UniqueHandle& UniqueHandle::operator=(UniqueHandle&& other) noexcept
    {
        if (this != &other)
        {
            Reset(other.Release());
        }
        return *this;
    }

    [[nodiscard]] HANDLE UniqueHandle::Get() const noexcept
    {
        return m_handle;
    }

    [[nodiscard]] bool UniqueHandle::IsValid() const noexcept
    {
        return m_handle != nullptr;
    }

    UniqueHandle::operator bool() const noexcept
    {
        return IsValid();
    }

    [[nodiscard]] HANDLE UniqueHandle::Release() noexcept
    {
        return std::exchange(m_handle, nullptr);
    }

    void UniqueHandle::Reset(HANDLE handle) noexcept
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

    HANDLE UniqueHandle::Normalize(HANDLE handle) noexcept
    {
        return handle == INVALID_HANDLE_VALUE ? nullptr : handle;
    }
}