#include "core/memory/PatternScanner.h"

namespace Andromeda::Core::Memory {
    namespace {
        std::vector<int> ParseSignature(std::string_view Signature)
        {
            std::vector<int> Bytes;
            for (std::size_t Index = 0; Index < Signature.size();) {
                while (Index < Signature.size() && Signature[Index] == ' ') ++Index;
                if (Index >= Signature.size()) break;
                if (Signature[Index] == '?') {
                    Bytes.push_back(-1);
                    while (Index < Signature.size() && Signature[Index] == '?') ++Index;
                    continue;
                }
                char* End = nullptr;
                const auto Value = std::strtoul(Signature.data() + Index, &End, 16);
                if (End == Signature.data() + Index) return {};
                Bytes.push_back(static_cast<int>(Value & 0xFF));
                Index = static_cast<std::size_t>(End - Signature.data());
            }
            return Bytes;
        }

    }

    PatternScanner::PatternScanner(HMODULE module) : m_Module(module)
    {
        if (!m_Module) return;
        const auto base = reinterpret_cast<std::uint8_t*>(m_Module);
        const auto dosHeader = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE) return;
        const auto ntHeader = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dosHeader->e_lfanew);
        if (ntHeader->Signature != IMAGE_NT_SIGNATURE) return;

        auto section = IMAGE_FIRST_SECTION(ntHeader);
        for (unsigned index = 0; index < ntHeader->FileHeader.NumberOfSections; ++index, ++section) {
            if (!(section->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
            m_Sections.push_back({ base + section->VirtualAddress, static_cast<std::size_t>(section->Misc.VirtualSize) });
        }
    }

    std::uint8_t* PatternScanner::Find(std::string_view Signature) const noexcept
    {
        if (!m_Module || Signature.empty() || m_Sections.empty()) return nullptr;
        const std::string key(Signature);
        if (const auto cached = m_Cache.find(key); cached != m_Cache.end()) return cached->second;
        const auto Pattern = ParseSignature(Signature);
        if (Pattern.empty()) return nullptr;

        for (const auto& Section : m_Sections) {
            auto Bytes = Section.bytes;
            const auto Size = Section.size;
            for (std::size_t Offset = 0; Offset + Pattern.size() <= Size; ++Offset) {
                std::size_t ByteIndex = 0;
                while (ByteIndex < Pattern.size() && (Pattern[ByteIndex] < 0 || Bytes[Offset + ByteIndex] == Pattern[ByteIndex])) ++ByteIndex;
                if (ByteIndex == Pattern.size()) {
                    auto result = Bytes + Offset;
                    m_Cache.emplace(key, result);
                    return result;
                }
            }
        }
        m_Cache.emplace(key, nullptr);
        return nullptr;
    }

    std::uint8_t* PatternScanner::ResolveRip(std::uint8_t* Displacement) noexcept
    {
        return Displacement ? Displacement + 4 + *reinterpret_cast<std::int32_t*>(Displacement) : nullptr;
    }
}