#pragma once

#include "includes/Includes.h"

namespace Andromeda::Core::Memory { class PatternScanner; }

namespace Andromeda::Budget {

    class TextureBudget final {
    public:
        TextureBudget(Core::Memory::PatternScanner& scanner, std::filesystem::path configuration);

        void Locate();
        void InitializeOffLoaderLock() noexcept;
        void Tick() noexcept;
        std::uint64_t CurrentGameBudget() const noexcept { return m_Current; }

    private:
        static constexpr std::uint64_t ChooseAutomatic(std::uint64_t Available, std::uint64_t Current) noexcept;
        bool TableIsSane(std::uint64_t* Table, std::uint64_t& Current) noexcept;
        void ProbeAdapter();
        void Decide();
        void WriteTable();

        Core::Memory::PatternScanner& m_Scanner;
        std::filesystem::path m_Configuration;
        std::uint64_t* m_Table{};
        std::uint64_t m_Target{}, m_Current{}, m_Dedicated{}, m_Available{};
        double m_Requested{ -1.0 };
        bool m_Faulted{};
        long m_Writes{};
    };
}