#pragma once

#include "includes/Includes.h"

namespace Andromeda::Core {

    struct Paths final {
        std::filesystem::path PluginDirectory;
        std::filesystem::path OverridesDirectory;
        std::filesystem::path LogFile;
        std::filesystem::path InflightFile;
        std::filesystem::path QuarantineFile;
        std::filesystem::path BudgetFile;
        std::filesystem::path OffMarker;
        std::filesystem::path UpdateCheckMarker;

        static Paths FromModule(HMODULE Module);
    };
}