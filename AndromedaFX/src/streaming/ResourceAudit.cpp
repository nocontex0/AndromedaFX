#include "streaming/ResourceAudit.h"
#include "core/Logger.h"

namespace Andromeda::Streaming {

    std::uint64_t ResourceAudit::DecodeSizeFlags(std::uint32_t f) noexcept
    {
        const std::uint64_t pages = ((f >> 27) & 1) + (((f >> 26) & 1) << 1) +
            (((f >> 25) & 1) << 2) + (((f >> 24) & 1) << 3) + (((f >> 17) & 0x7f) << 4) +
            (((f >> 11) & 0x3f) << 5) + (((f >> 7) & 0xf) << 6) + (((f >> 5) & 3) << 7) +
            (((f >> 4) & 1) << 8);
        return (0x200ull << (f & 0xf)) * pages;
    }

    ResourceCost ResourceAudit::Inspect(const std::filesystem::path& file) noexcept
    {
        FILE* stream = nullptr;
        if (_wfopen_s(&stream, file.c_str(), L"rb") != 0 || !stream) return {};
        std::uint32_t header[4]{};
        const auto read = std::fread(header, sizeof(std::uint32_t), 4, stream);
        std::fclose(stream);
        if (read != 4 || header[0] != 0x37435352) return {};
        return { DecodeSizeFlags(header[2]), DecodeSizeFlags(header[3]), true };
    }

    bool ResourceAudit::IsUnsafe(const std::filesystem::path& file, std::string_view key, bool quiet)
    {
        auto cost = Inspect(file);
        if (!cost.rsc7) {
            std::error_code ec;
            cost.physicalBytes = std::filesystem::file_size(file, ec);
            if (ec) {
                if (!quiet) Core::Logger::Instance().Warning(Core::LogChannel::Safety,
                    LANG("%.*s okunamadığı için yüklenmedi", "%.*s was not loaded because it could not be read"),
                    static_cast<int>(key.size()), key.data());
                return true;
            }
        }
        const auto worst = (std::max)(cost.virtualBytes, cost.physicalBytes);
        if (worst <= maximumSegmentBytes) return false;
        if (!quiet) Core::Logger::Instance().Warning(Core::LogChannel::Safety,
            LANG("%.*s yüklenmedi: %.1f MB boyutundaki %s bölümü 32 MB sınırını aşıyor",
                "%.*s was rejected: its %.1f MB %s segment exceeds the 32 MB limit"),
            static_cast<int>(key.size()), key.data(), worst / 1048576.0,
            cost.virtualBytes > cost.physicalBytes ? LANG("model", "mesh") : LANG("doku", "texture"));
        return true;
    }
}