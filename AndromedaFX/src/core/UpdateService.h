#pragma once

#include "includes/Includes.h"

namespace Andromeda::Core {

    struct Paths;

    class UpdateService final {
    public:
        explicit UpdateService(const Paths& Paths);
        void Start();

    private:
        static DWORD WINAPI ThreadEntry(void* Context);
        static int CompareVersions(std::string_view Left, std::string_view Right);
        static std::string FindReleaseTag(const std::string& Response);
        static std::wstring ToWide(std::string_view Text);
        void Check();

        std::filesystem::path m_OffMarker;
        std::filesystem::path m_UpdateCheckMarker;
    };
}