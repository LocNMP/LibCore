// Phụ trách: TV6

#include "infrastructure/ConsolePlatform.h"

#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace ConsolePlatform
{
#ifdef _WIN32
    namespace
    {
        WORD gDefaultAttrs = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
        bool gAttrsSaved = false;

        void EnsureDefaultSaved()
        {
            if (!gAttrsSaved)
            {
                HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
                CONSOLE_SCREEN_BUFFER_INFO csbi;
                if (GetConsoleScreenBufferInfo(h, &csbi))
                {
                    gDefaultAttrs = csbi.wAttributes;
                }
                gAttrsSaved = true;
            }
        }
    }
#endif

    void InitUtf8Console()
    {
#ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
        EnsureDefaultSaved();
#endif
    }

    void SetTextColor(Color color)
    {
#ifdef _WIN32
        EnsureDefaultSaved();
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        switch (color)
        {
            case Color::Green:  SetConsoleTextAttribute(h, FOREGROUND_GREEN | FOREGROUND_INTENSITY); break;
            case Color::Blue:   SetConsoleTextAttribute(h, FOREGROUND_BLUE | FOREGROUND_INTENSITY); break;
            case Color::Yellow: SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY); break;
            case Color::Default: SetConsoleTextAttribute(h, gDefaultAttrs); break;
        }
#else
        switch (color)
        {
            case Color::Green:   std::cout << "\033[32m"; break;
            case Color::Blue:    std::cout << "\033[34m"; break;
            case Color::Yellow:  std::cout << "\033[33m"; break;
            case Color::Default: std::cout << "\033[0m";  break;
        }
#endif
    }

    void ResetTextColor()
    {
        SetTextColor(Color::Default);
    }
}
