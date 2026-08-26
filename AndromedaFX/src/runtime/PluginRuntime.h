#pragma once
#include "includes/Includes.h"

namespace Andromeda::Budget { class TextureBudget; }
namespace Andromeda::Core { struct Paths; class UpdateService; }
namespace Andromeda::Core::Memory { class PatternScanner; }
namespace Andromeda::Placement { class PlacementService; }
namespace Andromeda::Streaming { class OverrideService; }

namespace Andromeda::Runtime {
    class PluginRuntime final {
    public:
        static PluginRuntime& Instance();
        bool Initialize(HMODULE Module) noexcept;
        void Shutdown() noexcept;

    private:
        static DWORD WINAPI HeartbeatThunk(void* Context);
        void Heartbeat();
        bool InitializeUnsafe(HMODULE Module);
        std::unique_ptr<Core::Paths> m_Paths;
        std::unique_ptr<Core::Memory::PatternScanner> m_Scanner;
        std::unique_ptr<Streaming::OverrideService> m_Overrides;
        std::unique_ptr<Placement::PlacementService> m_Placement;
        std::unique_ptr<Budget::TextureBudget> m_Budget;
        std::unique_ptr<Core::UpdateService> m_UpdateService;
        std::mutex m_GameDataMutex;
        std::atomic_bool m_Stopping{};
    };
}