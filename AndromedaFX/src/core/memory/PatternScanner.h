#pragma once

#include "includes/Includes.h"

namespace Andromeda::Core::Memory {

    class PatternScanner final {
    public:
        explicit PatternScanner(HMODULE Module = GetModuleHandleW(nullptr));

        std::uint8_t* Find(std::string_view Signature) const noexcept;
        static std::uint8_t* ResolveRip(std::uint8_t* Displacement) noexcept;

    private:
        struct Section final {
            std::uint8_t* bytes{};
            std::size_t size{};
        };

        HMODULE m_Module{};
        std::vector<Section> m_Sections;
        mutable std::unordered_map<std::string, std::uint8_t*> m_Cache;
    };
}