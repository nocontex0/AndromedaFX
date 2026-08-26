#include "runtime/PluginRuntime.h"
#include "budget/TextureBudget.h"
#include "core/Console.h"
#include "core/Logger.h"
#include "core/Paths.h"
#include "core/UpdateService.h"
#include "core/memory/PatternScanner.h"
#include "placement/PlacementService.h"
#include "streaming/OverrideService.h"

namespace Andromeda::Runtime {

    PluginRuntime& PluginRuntime::Instance() { static PluginRuntime runtime; return runtime; }
    bool PluginRuntime::InitializeUnsafe(HMODULE module)
    {
        m_Paths = std::make_unique<Core::Paths>(Core::Paths::FromModule(module));
        Core::Logger::Instance().Initialize(m_Paths->LogFile);
        Core::Logger::Instance().Info(Core::LogChannel::Core, "%s %s", PROJECT_NAME, PROJECT_VERSION);
        m_Scanner = std::make_unique<Core::Memory::PatternScanner>();
        m_Placement = std::make_unique<Placement::PlacementService>(*m_Scanner, m_GameDataMutex);
        m_Budget = std::make_unique<Budget::TextureBudget>(*m_Scanner, m_Paths->BudgetFile);
        m_Overrides = std::make_unique<Streaming::OverrideService>(*m_Scanner, *m_Paths, m_GameDataMutex);
        m_UpdateService = std::make_unique<Core::UpdateService>(*m_Paths);
        m_Overrides->AttachPlacement(m_Placement.get());
        m_Overrides->Scan();
        m_Placement->LoadDirectory(m_Paths->OverridesDirectory);
        m_Budget->Locate();
        if (!m_Overrides->InstallHook()) Core::Logger::Instance().Error(Core::LogChannel::Core,
            LANG("streaming hook kurulamadı; eklenti bu oturumda işlem yapmayacak", "streaming hook could not be installed; the plugin will stay inactive"));
        const HANDLE heartbeat = CreateThread(nullptr, 0, HeartbeatThunk, this, 0, nullptr);
        if (heartbeat) CloseHandle(heartbeat);
        m_UpdateService->Start();
        Core::Logger::Instance().Flush();
        return true;
    }

    bool PluginRuntime::Initialize(HMODULE module) noexcept
    {
        __try { return InitializeUnsafe(module); }
        __except (GetExceptionCode() == EXCEPTION_STACK_OVERFLOW ? EXCEPTION_CONTINUE_SEARCH : EXCEPTION_EXECUTE_HANDLER) {
            Core::Logger::Instance().Error(Core::LogChannel::Core,
                LANG("başlatma sırasında %08x hatası oluştu; eklenti kapatıldı", "startup failed with %08x; the plugin was disabled"),
                static_cast<unsigned>(GetExceptionCode()));
            return false;
        }
    }

    DWORD WINAPI PluginRuntime::HeartbeatThunk(void* context) { static_cast<PluginRuntime*>(context)->Heartbeat(); return 0; }
    void PluginRuntime::Heartbeat()
    {
        if (Core::Console::Prompt() && Core::Console::Initialize()) Core::Logger::Instance().Info(Core::LogChannel::Core,
            LANG("debug konsolu açıldı", "debug console opened"));
        m_Budget->InitializeOffLoaderLock();
        unsigned beat = 0;
        while (!m_Stopping) {
            Sleep(1000);
            m_Overrides->Tick();
            m_Placement->Tick();
            m_Budget->Tick();
            Core::Logger::Instance().Flush();
            if (++beat % 15 == 0) Core::Logger::Instance().Trace(Core::LogChannel::Core,
                LANG("arka plan kontrolü tamamlandı: %u", "background check completed: %u"), beat / 15);
        }
    }

    void PluginRuntime::Shutdown() noexcept
    {
        m_Stopping = true;
        if (m_Overrides) m_Overrides->Shutdown();
        Core::Console::Shutdown();
        Core::Logger::Instance().Shutdown();
    }
}