#include "placement/PlacementService.h"
#include "core/Logger.h"
#include "core/memory/PatternScanner.h"
#include "includes/Signatures.h"

namespace Andromeda::Placement {

    namespace {

        bool readText(const std::string& xml, std::size_t from, std::size_t to, const char* tag, std::string& output)
        {
            const std::string open = std::string("<") + tag + ">";
            auto begin = xml.find(open, from);
            if (begin == std::string::npos || begin >= to) return false;
            begin += open.size();
            const auto end = xml.find('<', begin);
            if (end == std::string::npos || end > to) return false;
            output = xml.substr(begin, end - begin);
            return true;
        }

        bool readFloat(const std::string& xml, std::size_t from, std::size_t to, const char* tag, const char* attribute, float& output)
        {
            const std::string open = std::string("<") + tag;
            auto begin = xml.find(open, from);
            if (begin == std::string::npos || begin >= to) return false;
            const auto tagEnd = xml.find('>', begin);
            if (tagEnd == std::string::npos || tagEnd > to) return false;
            const std::string key = std::string(attribute) + "=\"";
            const auto value = xml.find(key, begin);
            if (value == std::string::npos || value >= tagEnd) return false;
            output = std::strtof(xml.c_str() + value + key.size(), nullptr);
            return true;
        }

    }

    PlacementService::PlacementService(Core::Memory::PatternScanner& scanner, std::mutex& gameDataMutex)
        : m_Scanner(scanner), m_Mutex(gameDataMutex) {}

    std::uint32_t PlacementService::Joaat(std::string_view text) noexcept
    {
        std::uint32_t hash = 0;
        for (unsigned char c : text) {
            hash += static_cast<unsigned char>(std::tolower(c));
            hash += hash << 10;
            hash ^= hash >> 6;
        }
        hash += hash << 3;
        hash ^= hash >> 11;
        hash += hash << 15;
        return hash;
    }

    std::vector<Collection> PlacementService::Parse(const std::filesystem::path& file)
    {
        std::ifstream input(file, std::ios::binary);
        if (!input) return {};
        const std::string xml(std::istreambuf_iterator<char>(input), {});
        const auto presetsBegin = xml.find("<presets>");
        const auto presetsEnd = xml.find("</presets>");
        if (presetsBegin == std::string::npos || presetsEnd == std::string::npos) {
            Core::Logger::Instance().Warning(Core::LogChannel::Placement,
                LANG("%ls dosyasında <presets> bulunamadı", "%ls does not contain <presets>"), file.filename().c_str());
            return {};
        }

        Collection collection;
        const std::string label = file.filename().string();
        collection.source = file.generic_string();
        if (!readText(xml, presetsEnd, xml.size(), "nameHash", collection.name)) {
            Core::Logger::Instance().Warning(Core::LogChannel::Placement,
                LANG("%s dosyasında koleksiyon nameHash değeri yok", "%s has no collection nameHash"), label.c_str());
            return {};
        }
        collection.hash = Joaat(collection.name);

        for (auto cursor = presetsBegin; (cursor = xml.find("<Item", cursor)) != std::string::npos && cursor < presetsEnd;) {
            const auto itemEnd = xml.find("</Item>", cursor);
            if (itemEnd == std::string::npos || itemEnd > presetsEnd) break;
            Preset preset{};
            std::string name;
            const bool valid = readText(xml, cursor, itemEnd, "nameHash", name) &&
                readFloat(xml, cursor, itemEnd, "uvPos", "x", preset.values[0]) &&
                readFloat(xml, cursor, itemEnd, "uvPos", "y", preset.values[1]) &&
                readFloat(xml, cursor, itemEnd, "scale", "x", preset.values[2]) &&
                readFloat(xml, cursor, itemEnd, "scale", "y", preset.values[3]) &&
                readFloat(xml, cursor, itemEnd, "rotation", "value", preset.values[4]);
            if (valid) {
                preset.hash = Joaat(name);
                collection.presets.push_back(preset);
            }
            cursor = itemEnd + 7;
        }
        if (collection.presets.size() < 3) {
            Core::Logger::Instance().Warning(Core::LogChannel::Placement,
                LANG("%s için en az üç preset gerekli", "%s needs at least three presets"), label.c_str());
            return {};
        }
        return { std::move(collection) };
    }

    void PlacementService::LoadDirectory(const std::filesystem::path& directory)
    {
        std::error_code ec;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(directory, ec)) {
            if (!entry.is_regular_file() || entry.path().extension() != L".xml") continue;
            auto parsed = Parse(entry.path());
            for (auto& collection : parsed) {
                Core::Logger::Instance().Info(Core::LogChannel::Placement,
                    LANG("%s koleksiyonu %zu preset ile hazır (%s)", "%s is ready with %zu presets (%s)"),
                    collection.name.c_str(), collection.presets.size(), entry.path().lexically_relative(directory).generic_string().c_str());
                m_Collections.push_back(std::move(collection));
            }
        }
    }

    void PlacementService::Reload(const std::filesystem::path& file)
    {
        auto fresh = Parse(file);
        if (fresh.empty()) return;
        std::scoped_lock lock(m_Mutex);
        for (auto& incoming : fresh) {
            auto old = std::find_if(m_Collections.begin(), m_Collections.end(), [&](const Collection& value) { return value.source == incoming.source; });
            if (old != m_Collections.end() && old->solved && old->hash == incoming.hash && old->presets.size() == incoming.presets.size()) {
                bool sameNames = true;
                for (std::size_t i = 0; i < incoming.presets.size(); ++i) sameNames &= old->presets[i].hash == incoming.presets[i].hash;
                if (sameNames) {
                    incoming.arrayOffset = old->arrayOffset;
                    incoming.nameOffset = old->nameOffset;
                    incoming.stride = old->stride;
                    incoming.valuesOffset = old->valuesOffset;
                    incoming.solved = true;
                }
            }
            Core::Logger::Instance().Info(Core::LogChannel::Placement,
                LANG("%s yeniden okundu: %zu preset%s", "%s reloaded: %zu presets%s"), incoming.name.c_str(), incoming.presets.size(), incoming.solved ? LANG(", bellek düzeni korundu", ", memory layout retained") : "");
            if (old == m_Collections.end()) m_Collections.push_back(std::move(incoming)); else *old = std::move(incoming);
        }
    }

    void PlacementService::Locate()
    {
        auto match = m_Scanner.Find(PED_DECORATION_MANAGER_SIG);
        if (!match) {
            Core::Logger::Instance().Error(Core::LogChannel::Placement,
                LANG("decoration manager signature bulunamadı", "decoration manager signature was not found"));
            return;
        }
        auto comparator = Core::Memory::PatternScanner::ResolveRip(match + 7);
        m_Manager = reinterpret_cast<std::uint8_t**>(Core::Memory::PatternScanner::ResolveRip(comparator + 3));
        m_CollectionsOffset = *reinterpret_cast<std::int32_t*>(comparator + 10);
        if (m_CollectionsOffset <= 0 || m_CollectionsOffset > 0x10000) {
            m_Manager = nullptr;
            Core::Logger::Instance().Error(Core::LogChannel::Placement,
                LANG("koleksiyon offset değeri doğrulamadan geçemedi", "collection offset failed validation"));
        }
    }

    bool PlacementService::SolveUnsafe(Collection& collection, std::uint8_t* gameCollection)
    {
        const auto count = collection.presets.size();
        for (std::uint32_t arrayOffset = 0; arrayOffset + 10 <= 0xa0; arrayOffset += 8) {
            auto array = *reinterpret_cast<std::uint8_t**>(gameCollection + arrayOffset);
            if (reinterpret_cast<std::uintptr_t>(array) < 0x10000 || *reinterpret_cast<std::uint16_t*>(gameCollection + arrayOffset + 8) != count) continue;
            for (std::uint32_t nameOffset = 0; nameOffset + 4 <= 0x80; nameOffset += 4) {
                if (*reinterpret_cast<std::uint32_t*>(array + nameOffset) != collection.presets.front().hash) continue;
                for (std::uint32_t stride = 4; stride <= 0x100; stride += 4) {
                    bool hashesMatch = true;
                    for (std::size_t i = 1; i < count && i < 6; ++i) hashesMatch &= *reinterpret_cast<std::uint32_t*>(array + nameOffset + i * stride) == collection.presets[i].hash;
                    if (!hashesMatch) continue;
                    for (std::uint32_t valuesOffset = 0; valuesOffset + 20 <= stride; valuesOffset += 4) {
                        std::size_t hits = 0;
                        for (std::size_t i = 0; i < count; ++i) {
                            auto values = reinterpret_cast<float*>(array + i * stride + valuesOffset);
                            bool matches = true;
                            for (int field = 0; field < 5; ++field) matches &= std::fabs(values[field] - collection.presets[i].values[field]) <= 1e-3f;
                            hits += matches;
                        }
                        if (hits * 10 < count * 7) continue;
                        collection.arrayOffset = arrayOffset;
                        collection.nameOffset = nameOffset;
                        collection.stride = stride;
                        collection.valuesOffset = valuesOffset;
                        collection.solved = true;
                        Core::Logger::Instance().Info(Core::LogChannel::Placement,
                            LANG("%s bellek düzeni doğrulandı: %zu/%zu eşleşme", "%s memory layout verified: %zu/%zu matches"), collection.name.c_str(), hits, count);
                        return true;
                    }
                }
            }
        }
        return false;
    }

    bool PlacementService::Solve(Collection& collection, std::uint8_t* gameCollection) noexcept
    {
        __try { return SolveUnsafe(collection, gameCollection); }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            collection.disabled = true;
            Core::Logger::Instance().Error(Core::LogChannel::Placement,
                LANG("%s çözümlenirken bellek okunamadı", "memory became unreadable while resolving %s"), collection.name.c_str());
            return false;
        }
    }

    void PlacementService::TickUnsafe()
    {
        if (!m_Located) { m_Located = true; Locate(); }
        if (!m_Manager || !*m_Manager) return;
        auto manager = *m_Manager;
        auto gameCollections = *reinterpret_cast<std::uint8_t**>(manager + m_CollectionsOffset);
        const auto count = *reinterpret_cast<std::uint16_t*>(manager + m_CollectionsOffset + 8);
        if (!gameCollections || !count || count > 1000) return;

        for (auto& collection : m_Collections) {
            if (collection.disabled) continue;
            std::uint8_t* gameCollection = nullptr;
            for (std::uint16_t i = 0; i < count; ++i) {
                auto candidate = gameCollections + static_cast<std::size_t>(i) * 0xa0;
                if (*reinterpret_cast<std::uint32_t*>(candidate + 0x10) == collection.hash) { gameCollection = candidate; break; }
            }
            if (!gameCollection || (!collection.solved && !Solve(collection, gameCollection))) continue;
            auto presets = *reinterpret_cast<std::uint8_t**>(gameCollection + collection.arrayOffset);
            if (reinterpret_cast<std::uintptr_t>(presets) < 0x10000 || *reinterpret_cast<std::uint32_t*>(presets + collection.nameOffset) != collection.presets.front().hash) {
                collection.solved = false;
                continue;
            }
            for (std::size_t i = 0; i < collection.presets.size(); ++i) {
                auto values = reinterpret_cast<float*>(presets + i * collection.stride + collection.valuesOffset);
                for (int field = 0; field < 5; ++field) {
                    if (std::fabs(values[field] - collection.presets[i].values[field]) <= 1e-4f) continue;
                    values[field] = collection.presets[i].values[field];
                    if (++collection.writes <= 40) Core::Logger::Instance().Trace(Core::LogChannel::Placement,
                        LANG("%s preset %zu alan %d güncellendi: %f", "%s preset %zu field %d updated: %f"), collection.name.c_str(), i, field, values[field]);
                }
            }
        }
    }

    void PlacementService::TickGuarded() noexcept
    {
        __try { TickUnsafe(); }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            m_Faulted = true;
            Core::Logger::Instance().Error(Core::LogChannel::Placement,
                LANG("bellek hatası oluştu; özellik bu oturum için kapatıldı", "memory fault; feature disabled for this session"));
        }
    }

    void PlacementService::Tick() noexcept
    {
        if (m_Faulted || m_Collections.empty()) return;
        std::scoped_lock lock(m_Mutex);
        TickGuarded();
    }
}