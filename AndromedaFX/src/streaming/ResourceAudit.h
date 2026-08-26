#pragma once

#include "includes/Includes.h"

namespace Andromeda::Streaming {

    struct ResourceCost final {
        std::uint64_t virtualBytes{};
        std::uint64_t physicalBytes{};
        bool rsc7{};
    };

    class ResourceAudit final {
    public:
        static constexpr std::uint64_t maximumSegmentBytes = 32ull << 20;
        static constexpr std::uint64_t heavyResourceBytes = 8ull << 20;

        static ResourceCost Inspect(const std::filesystem::path& File) noexcept;
        static bool IsUnsafe(const std::filesystem::path& File, std::string_view Key, bool Quiet = false);

    private:
        static std::uint64_t DecodeSizeFlags(std::uint32_t Flags) noexcept;
    };
}