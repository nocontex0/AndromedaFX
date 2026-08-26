#pragma once

#include "includes/Includes.h"

namespace Andromeda::Core {

    class Console final {
    public:
        static bool Prompt();
        static bool Initialize();
        static void Shutdown() noexcept;
        static bool Ready() noexcept;

    private:
        static std::atomic_bool s_Ready;
        static bool s_Owned;
    };
}