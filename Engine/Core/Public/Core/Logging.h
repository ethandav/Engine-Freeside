#pragma once

#include <cstdint>
#include <string_view>

namespace FS::Log
{
    enum class Level : std::uint8_t
    {
        Trace,      // Extremely detailed diagnostics
        Debug,      // Developer diagnostics
        Info,       // Normal Engine Events
        Warning,    // Unexpected, but recoverable conditions
        Error,      // Failed operation
        Off
    };

    [[nodiscard]] constexpr bool ShouldLog(Level messageLevel, Level minimumLevel) noexcept
    {
        return messageLevel != Level::Off && messageLevel >= minimumLevel;
    }

    struct Category
    {
        [[nodiscard]] constexpr bool IsEnabled(Level messageLevel) const noexcept
        {
            return ShouldLog(messageLevel, minimumLevel);
        }
        std::string_view name;
        Level minimumLevel;
    };
}