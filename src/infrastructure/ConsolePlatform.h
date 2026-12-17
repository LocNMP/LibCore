#ifndef INFRASTRUCTURE_CONSOLE_PLATFORM_H
#define INFRASTRUCTURE_CONSOLE_PLATFORM_H

// Phụ trách: TV6
// Nơi DUY NHẤT trong dự án được phép #include <windows.h>.

// Platform-specific console utilities (UTF-8 & text colors), isolated in Infrastructure.
namespace ConsolePlatform
{
    enum class Color
    {
        Default,
        Green,
        Blue,
        Yellow
    };

    void InitUtf8Console();
    void SetTextColor(Color color);
    void ResetTextColor();
}

#endif
