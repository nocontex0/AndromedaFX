#include "core/Console.h"

namespace Andromeda::Core {

    std::atomic_bool Console::s_Ready{};
    bool Console::s_Owned{};

    bool Console::Prompt()
    {
#if CONSOLE_ENABLED
        return MessageBoxA(nullptr,
            LANG("Eklenti başarıyla yüklendi. Debug konsolunu açmak istiyor musunuz?",
                "Plugin loaded successfully. Do you want to open the debug console?"),
            PROJECT_NAME, MB_YESNO | MB_ICONINFORMATION | MB_SETFOREGROUND) == IDYES;
#else
        return false;
#endif
    }

    bool Console::Initialize()
    {
#if CONSOLE_ENABLED
        if (s_Ready) return true;
        s_Owned = GetConsoleWindow() == nullptr;
        if (s_Owned && !AllocConsole()) return false;

        SetConsoleTitleA(PROJECT_NAME " " PROJECT_VERSION);
        SetConsoleCP(CP_UTF8);
        SetConsoleOutputCP(CP_UTF8);

        FILE* stream = nullptr;
        freopen_s(&stream, "CONOUT$", "w", stdout);
        freopen_s(&stream, "CONOUT$", "w", stderr);

        if (s_Owned) {
            if (const HWND window = GetConsoleWindow()) {
                if (const HMENU menu = GetSystemMenu(window, FALSE)) {
                    DeleteMenu(menu, SC_CLOSE, MF_BYCOMMAND);
                    DrawMenuBar(window);
                }
            }
        }

        s_Ready = true;
        return true;
#else
        return false;
#endif
    }

    void Console::Shutdown() noexcept
    {
#if CONSOLE_ENABLED
        if (!s_Ready.exchange(false)) return;
        std::fflush(stdout);
        std::fflush(stderr);
        if (s_Owned) FreeConsole();
        s_Owned = false;
#endif
    }

    bool Console::Ready() noexcept
    {
        return s_Ready;
    }
}