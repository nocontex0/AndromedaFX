#include "core/Paths.h"

namespace Andromeda::Core {

    Paths Paths::FromModule(HMODULE module)
    {
        std::wstring buffer(32768, L'\0');
        const DWORD length = GetModuleFileNameW(module, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0 || length == buffer.size()) throw std::runtime_error("plugin path cannot be resolved");
        buffer.resize(length);

        Paths paths;
        paths.PluginDirectory = std::filesystem::path(buffer).parent_path();
        paths.OverridesDirectory = paths.PluginDirectory / L"andromeda_overrides";
        paths.LogFile = paths.PluginDirectory / L"AndromedaFX.log";
        paths.InflightFile = paths.OverridesDirectory / L"_inflight.txt";
        paths.QuarantineFile = paths.OverridesDirectory / L"_quarantine.txt";
        paths.BudgetFile = paths.OverridesDirectory / L"_budget.txt";
        paths.OffMarker = paths.OverridesDirectory / L"_OFF";
        paths.UpdateCheckMarker = paths.OverridesDirectory / UPDATE_CHECK_MARKER;
        return paths;
    }
}