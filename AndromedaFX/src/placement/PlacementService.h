#pragma once

#include "includes/Includes.h"

namespace Andromeda::Core::Memory { class PatternScanner; }

namespace Andromeda::Placement {

    struct Preset final {
        std::uint32_t hash{};
        float values[5]{};
    };

    struct Collection final {
        std::string name;
        std::string source;
        std::uint32_t hash{};
        std::vector<Preset> presets;
        std::uint32_t arrayOffset{}, nameOffset{}, stride{}, valuesOffset{};
        bool solved{}, disabled{};
        long writes{};
    };

    class PlacementService final {
    public:
        PlacementService(Core::Memory::PatternScanner& scanner, std::mutex& gameDataMutex);

        void LoadDirectory(const std::filesystem::path& Directory);
        void Reload(const std::filesystem::path& File);
        void Tick() noexcept;

    private:
        static std::uint32_t Joaat(std::string_view Text) noexcept;
        static std::vector<Collection> Parse(const std::filesystem::path& File);
        void Locate();
        bool Solve(Collection& CollectionData, std::uint8_t* GameCollection) noexcept;
        bool SolveUnsafe(Collection& CollectionData, std::uint8_t* GameCollection);
        void TickUnsafe();
        void TickGuarded() noexcept;

        Core::Memory::PatternScanner& m_Scanner;
        std::mutex& m_Mutex;
        std::vector<Collection> m_Collections;
        std::uint8_t** m_Manager{};
        std::int32_t m_CollectionsOffset{ -1 };
        bool m_Located{}, m_Faulted{};
    };

}