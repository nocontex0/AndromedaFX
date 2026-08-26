#include "streaming/OverrideService.h"
#include "core/Logger.h"
#include "core/Paths.h"
#include "core/memory/PatternScanner.h"
#include "includes/Signatures.h"
#include "placement/PlacementService.h"
#include "streaming/ResourceAudit.h"
#include "MinHook.h"

namespace Andromeda::Streaming {

    OverrideService* OverrideService::s_Active = nullptr;

    OverrideService::OverrideService(Core::Memory::PatternScanner& scanner, const Core::Paths& paths, std::mutex& gameDataMutex)
        : m_Scanner(scanner), m_Paths(paths), m_Mutex(gameDataMutex)
    {
        m_Disabled = std::filesystem::exists(m_Paths.OffMarker);
        s_Active = this;
    }

    std::string OverrideService::ToLower(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char Character) { return static_cast<char>(std::tolower(Character)); });
        return value;
    }

    std::string_view OverrideService::GetCollection(std::string_view key)
    {
        const auto slash = key.find('/');
        return key.substr(0, slash);
    }

    bool OverrideService::IsAllowed(std::string_view key)
    {
        const auto slash = key.find('/');
        if (slash == std::string_view::npos) return key.size() > 4 && key.substr(key.size() - 4) == ".ytd";
        const auto collection = key.substr(0, slash);
        return collection.starts_with("mp_m_freemode_01") || collection.starts_with("mp_f_freemode_01");
    }

    bool OverrideService::ResolveAsset(const std::filesystem::path& file, const std::filesystem::path& root,
        std::string& source, std::string& slot)
    {
        source = file.lexically_relative(root).generic_string();
        const std::string fileName = ToLower(file.filename().string());
        const std::string extension = ToLower(file.extension().string());

        for (const auto& part : file.lexically_relative(root).parent_path()) {
            const std::string directory = ToLower(part.string());
            if (directory.starts_with("mp_m_freemode_01") || directory.starts_with("mp_f_freemode_01")) {
                slot = directory + "/" + fileName;
                return IsAllowed(slot);
            }
        }

        if (extension != ".ytd") return false;
        slot = fileName;
        return true;
    }

    std::string OverrideService::DisplayPath(std::string_view file) const
    {
        return std::filesystem::path(file).lexically_relative(m_Paths.OverridesDirectory).generic_string();
    }

    void OverrideService::LoadQuarantine()
    {
        if (std::filesystem::exists(m_Paths.InflightFile)) {
            std::ifstream inflight(m_Paths.InflightFile);
            std::ofstream quarantine(m_Paths.QuarantineFile, std::ios::app);
            std::string key;
            while (std::getline(inflight, key)) if (!key.empty() && m_Quarantine.insert(key).second) quarantine << key << '\n';
            Core::Logger::Instance().Warning(Core::LogChannel::Safety,
                LANG("önceki canlı değişiklik yarım kaldı; ilgili dosyalar karantinaya alındı", "the previous live change did not finish; affected files were quarantined"));
        }
        std::error_code ec;
        std::filesystem::remove(m_Paths.InflightFile, ec);
        std::ifstream quarantine(m_Paths.QuarantineFile);
        std::string key;
        while (std::getline(quarantine, key)) if (!key.empty()) m_Quarantine.insert(key);
        for (const auto& item : m_Quarantine) Core::Logger::Instance().Warning(Core::LogChannel::Safety,
            LANG("%s karantinada; yeniden denemek için _quarantine.txt dosyasını silin", "%s is quarantined; delete _quarantine.txt to retry"), item.c_str());
    }

    int OverrideService::Scan()
    {
        const auto started = GetTickCount64();
        std::error_code ec;
        std::filesystem::create_directories(m_Paths.OverridesDirectory, ec);
        m_Overrides.reserve(512);
        m_Redirects.reserve(512);
        m_OverrideIndex.reserve(512);
        m_CollectionsSeen.reserve(128);
        m_Snapshots.reserve(512);
        Core::Logger::Instance().Info(Core::LogChannel::Streaming,
            LANG("override klasörü taranıyor; alt klasör adları serbest", "scanning override directory; subfolder names are unrestricted"));
        LoadQuarantine();
        std::uint64_t totalVirtual = 0, totalPhysical = 0;
        std::vector<std::pair<std::uint64_t, std::string>> heavy;
        int count = 0;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(m_Paths.OverridesDirectory, ec)) {
            if (!entry.is_regular_file()) continue;
            const auto extension = ToLower(entry.path().extension().string());
            const auto relative = entry.path().lexically_relative(m_Paths.OverridesDirectory).generic_string();
            if (extension == ".meta") {
                Core::Logger::Instance().Info(Core::LogChannel::Safety,
                    LANG("%s metadata dosyası olduğu için işleme alınmadı", "%s was ignored because metadata does not affect rendering"), relative.c_str());
                continue;
            }
            if (extension != ".ytd" && extension != ".ydd") continue;
            std::string source;
            std::string key;
            if (!ResolveAsset(entry.path(), m_Paths.OverridesDirectory, source, key)) {
                Core::Logger::Instance().Warning(Core::LogChannel::Safety,
                    LANG("%s yüklenmedi; .ydd dosyası için bir freemode koleksiyon klasörü gerekli",
                        "%s was not loaded; a .ydd file requires a freemode collection folder"), relative.c_str());
                continue;
            }
            if (m_Quarantine.contains(key) || ResourceAudit::IsUnsafe(entry.path(), key)) continue;
            const auto absolute = entry.path().generic_string();
            if (const auto duplicate = m_Redirects.find(key); duplicate != m_Redirects.end()) {
                Core::Logger::Instance().Warning(Core::LogChannel::Safety,
                    LANG("aynı slot için ikinci kaynak atlandı: %s -> %s (kullanılan: %s)",
                        "duplicate source skipped for the same slot: %s -> %s (active: %s)"),
                    source.c_str(), key.c_str(), DisplayPath(duplicate->second).c_str());
                continue;
            }
            m_Overrides.push_back({ key, absolute });
            m_Redirects[key] = absolute;
            m_OverrideIndex[key] = m_Overrides.size() - 1;
            Core::Logger::Instance().Info(Core::LogChannel::Streaming,
                LANG("kaynak okundu: %s -> %s", "asset loaded from: %s -> %s"), source.c_str(), key.c_str());
            const auto cost = ResourceAudit::Inspect(entry.path());
            totalVirtual += cost.virtualBytes;
            totalPhysical += cost.physicalBytes;
            if (cost.virtualBytes + cost.physicalBytes >= ResourceAudit::heavyResourceBytes) heavy.emplace_back(cost.virtualBytes + cost.physicalBytes, key);
            ++count;
        }
        Core::Logger::Instance().Info(Core::LogChannel::Streaming,
            LANG("%d dosya %llu ms içinde hazırlandı; sistem %s", "%d files prepared in %llu ms; system is %s"), count,
            GetTickCount64() - started, m_Disabled ? LANG("kapalı", "disabled") : LANG("açık", "enabled"));
        if (totalVirtual + totalPhysical) Core::Logger::Instance().Info(Core::LogChannel::Streaming,
            LANG("toplam kaynak kullanımı: %.1f MB doku, %.1f MB diğer", "total resource usage: %.1f MB textures, %.1f MB other"), totalPhysical / 1048576.0, totalVirtual / 1048576.0);
        std::sort(heavy.rbegin(), heavy.rend());
        for (std::size_t i = 0; i < heavy.size() && i < 20; ++i) Core::Logger::Instance().Warning(Core::LogChannel::Safety,
            LANG("%s bellekte %.1f MB kullanıyor", "%s uses %.1f MB in memory"), heavy[i].second.c_str(), heavy[i].first / 1048576.0);
        return count;
    }

    void OverrideService::LocateInternals()
    {
        if (auto match = m_Scanner.Find(STREAMING_MANAGER_SIG)) m_Manager = reinterpret_cast<StreamingManager*>(Core::Memory::PatternScanner::ResolveRip(match + 11));
        if (m_Manager) Core::Logger::Instance().Info(Core::LogChannel::Streaming,
            LANG("streaming manager bağlantısı kuruldu", "streaming manager connected"));
        else Core::Logger::Instance().Warning(Core::LogChannel::Streaming,
            LANG("streaming manager bulunamadı; slot koruması kullanılamayacak", "streaming manager was not found; slot protection is unavailable"));

        if (auto match = m_Scanner.Find(RAW_STREAMER_SIG); match && match[-5] == 0xe8) m_GetRawStreamer = reinterpret_cast<GetRawStreamer>(Core::Memory::PatternScanner::ResolveRip(match - 4));
        if (auto match = m_Scanner.Find(RAW_STREAMER_ENTRY_SIG)) m_RawGetEntry = reinterpret_cast<RawGetEntry>(match - 0x14);
        Core::Logger::Instance().Info(Core::LogChannel::Reload,
            "rawStreamer=%s, getEntry=%s", m_GetRawStreamer ? "ready" : "missing", m_RawGetEntry ? "ready" : "missing");
    }

    bool OverrideService::InstallHook()
    {
        LocateInternals();
        auto match = m_Scanner.Find(REGISTER_RAW_STREAMING_FILE_SIG);
        if (!match) {
            Core::Logger::Instance().Error(Core::LogChannel::Streaming,
                LANG("registerRawStreamingFile signature bulunamadı", "registerRawStreamingFile signature was not found"));
            return false;
        }
        auto target = match - 0x25;
        auto status = MH_Initialize();
        if (status != MH_OK && status != MH_ERROR_ALREADY_INITIALIZED) return false;
        status = MH_CreateHook(target, &HookRegister, reinterpret_cast<void**>(&m_OriginalRegister));
        if (status != MH_OK) return false;
        status = MH_EnableHook(MH_ALL_HOOKS);
        Core::Logger::Instance().Info(Core::LogChannel::Streaming,
            LANG("hook kurulum sonucu: %s", "hook installation result: %s"), MH_StatusToString(status));
        return status == MH_OK;
    }

    void OverrideService::ClaimAll()
    {
        if (m_Registered) return;
        m_Registered = true;
        if (m_Manager && (!m_Manager->entries || m_Manager->entryCount <= 0 || m_Manager->entryCount > 10000000)) m_Manager = nullptr;
        for (auto& value : m_Overrides) {
            ClaimOne(value);
            Core::Logger::Instance().Trace(Core::LogChannel::Streaming,
                LANG("slot kaydedildi: %s, id=%u, handle=%08x", "slot registered: %s, id=%u, handle=%08x"), value.slot.c_str(), value.id, value.handle);
        }
        m_IdsReady = true;
    }

    int OverrideService::ClaimOne(Override& value) noexcept
    {
        __try {
            std::uint32_t id = 0xffffffff;
            m_OriginalRegister(&id, value.file.c_str(), m_Flag1, value.slot.c_str(), m_Flag2);
            value.id = id;
            if (id == 0xffffffff) return 1;
            if (m_Manager && m_Manager->entries && id < static_cast<std::uint32_t>(m_Manager->entryCount)) value.handle = m_Manager->entries[id].handle;
            return value.handle ? 0 : 2;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return 3; }
    }

    std::uint32_t* OverrideService::HookRegister(std::uint32_t* id, const char* name, bool first, const char* alias, bool second)
    {
        return s_Active->OnRegister(id, name, first, alias, second);
    }

    std::uint32_t* OverrideService::OnRegister(std::uint32_t* id, const char* name, bool first, const char* alias, bool second)
    {
        if (!alias) return m_OriginalRegister(id, name, first, alias, second);

        std::string normalized;
        std::string_view key(alias);
        if (std::any_of(key.begin(), key.end(), [](unsigned char value) { return std::isupper(value) != 0; })) {
            normalized = ToLower(std::string(key));
            key = normalized;
        }

        const char* redirect = nullptr;
        {
            std::scoped_lock lock(m_Mutex);
            if (!m_CapturedFlags) {
                m_Flag1 = first; m_Flag2 = second; m_CapturedFlags = true;
                Core::Logger::Instance().Trace(Core::LogChannel::Streaming,
                    LANG("kayıt bayrakları alındı: %d, %d", "registration flags captured: %d, %d"), first, second);
            }
            if (!m_Disabled) ClaimAll();
            const auto collection = GetCollection(key);
            if (m_CollectionsSeen.emplace(collection).second && m_CollectionsSeen.size() <= 500)
                Core::Logger::Instance().Trace(Core::LogChannel::Streaming,
                    LANG("koleksiyon görüldü: %-40.*s erişim=%s", "collection observed: %-40.*s access=%s"),
                    static_cast<int>(collection.size()), collection.data(), IsAllowed(key) ? LANG("izinli", "allowed") : LANG("engelli", "blocked"));
            if (!m_Disabled && IsAllowed(key)) {
                if (const auto it = m_Redirects.find(key); it != m_Redirects.end()) redirect = it->second.c_str();
            }
        }

        if (redirect) return m_OriginalRegister(id, redirect, first, alias, second);
        return m_OriginalRegister(id, name, first, alias, second);
    }

    bool OverrideService::Invalidate(std::uint32_t handle) noexcept
    {
        __try {
            auto streamer = m_GetRawStreamer ? m_GetRawStreamer() : nullptr;
            if (!streamer || !m_RawGetEntry) return false;
            auto entry = m_RawGetEntry(streamer, static_cast<std::uint16_t>(handle & 0xffff));
            if (!entry) return false;
            *reinterpret_cast<std::uint64_t*>(entry + 16) = 0;
            m_RawGetEntry(streamer, static_cast<std::uint16_t>(handle & 0xffff));
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    BOOL WINAPI OverrideService::HookPeekMessage(LPMSG message, HWND window, UINT min, UINT max, UINT remove)
    {
        auto self = s_Active;
        const auto thread = GetCurrentThreadId();
        if (!self->m_PumpThread) self->m_PumpThread = thread;
        if (self->m_OperationsPending && thread == self->m_PumpThread) self->DrainOperations();
        return self->m_OriginalPeek(message, window, min, max, remove);
    }

    bool OverrideService::InstallMainThreadPump()
    {
        auto module = reinterpret_cast<std::uint8_t*>(GetModuleHandleW(nullptr));
        auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(module);
        auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(module + dos->e_lfanew);
        const auto imports = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        if (!imports.VirtualAddress) return false;
        for (auto descriptor = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(module + imports.VirtualAddress); descriptor->Name; ++descriptor) {
            if (_stricmp(reinterpret_cast<const char*>(module + descriptor->Name), "user32.dll") != 0) continue;
            auto thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(module + descriptor->FirstThunk);
            auto original = reinterpret_cast<IMAGE_THUNK_DATA*>(module + descriptor->OriginalFirstThunk);
            for (; original->u1.AddressOfData; ++thunk, ++original) {
                if (original->u1.Ordinal & IMAGE_ORDINAL_FLAG) continue;
                auto name = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(module + original->u1.AddressOfData);
                if (std::strcmp(reinterpret_cast<const char*>(name->Name), "PeekMessageW")) continue;
                DWORD protection{};
                if (!VirtualProtect(&thunk->u1.Function, sizeof(void*), PAGE_READWRITE, &protection)) return false;
                m_OriginalPeek = reinterpret_cast<PeekMessage>(thunk->u1.Function);
                thunk->u1.Function = reinterpret_cast<ULONGLONG>(&HookPeekMessage);
                VirtualProtect(&thunk->u1.Function, sizeof(void*), protection, &protection);
                return true;
            }
        }
        return false;
    }

    void OverrideService::DrainOperations()
    {
        std::vector<LiveOperation> operations;
        {
            std::scoped_lock lock(m_Mutex);
            operations.swap(m_OperationQueue);
        }
        for (auto& operation : operations) {
            if (operation.kind == LiveOperation::Kind::Register) {
                const auto result = ClaimOne(operation.value);
                if (!result) {
                    Core::Logger::Instance().Info(Core::LogChannel::Reload,
                        LANG("yeni slot oturuma eklendi: %s -> %s", "new slot added to the session: %s -> %s"),
                        DisplayPath(operation.value.file).c_str(), operation.value.slot.c_str());
                    std::scoped_lock lock(m_Mutex);
                    m_Redirects[operation.value.slot] = operation.value.file;
                    m_OverrideIndex[operation.value.slot] = m_Overrides.size();
                    m_Overrides.push_back(std::move(operation.value));
                }
                else Core::Logger::Instance().Warning(Core::LogChannel::Reload,
                    LANG("%s oturum sırasında kaydedilemedi; yeniden başlatma gerekli (kod %d)", "%s could not be registered during the session; restart required (code %d)"), operation.value.slot.c_str(), result);
            }
            else {
                if (Invalidate(operation.value.handle)) Core::Logger::Instance().Info(Core::LogChannel::Reload,
                    LANG("dosya diskten yeniden okundu: %s -> %s", "file refreshed from disk: %s -> %s"),
                    DisplayPath(operation.value.file).c_str(), operation.value.slot.c_str());
                else Core::Logger::Instance().Warning(Core::LogChannel::Reload,
                    LANG("dosya yenilenemedi: %s", "file could not be refreshed: %s"), operation.value.slot.c_str());
            }
        }
        m_OperationsPending = false;
    }

    bool OverrideService::WaitForStableFile(const std::filesystem::path& file)
    {
        std::error_code ec;
        std::uintmax_t previousSize = std::filesystem::file_size(file, ec);
        if (ec) return false;
        auto previousWrite = std::filesystem::last_write_time(file, ec);
        if (ec) return false;

        for (int attempt = 0; attempt < 10; ++attempt) {
            Sleep(100);
            const auto size = std::filesystem::file_size(file, ec);
            if (ec) return false;
            const auto write = std::filesystem::last_write_time(file, ec);
            if (ec) return false;
            if (size == previousSize && write == previousWrite) return true;
            previousSize = size;
            previousWrite = write;
        }
        return false;
    }

    void OverrideService::ProcessPath(const std::filesystem::path& file, bool baseline,
    std::vector<std::filesystem::path>& changedXml, std::vector<LiveOperation>& operations)
    {
        std::error_code ec;
        const auto pathKey = file.generic_string();
        if (!std::filesystem::is_regular_file(file, ec)) return;

        auto write = std::filesystem::last_write_time(file, ec).time_since_epoch().count();
        if (ec) return;
        auto size = std::filesystem::file_size(file, ec);
        if (ec) return;

        auto found = m_Snapshots.find(pathKey);
        if (found != m_Snapshots.end() && found->second.writeTime == static_cast<std::uint64_t>(write) && found->second.size == size) return;
        if (!baseline && !WaitForStableFile(file)) return;
        if (!baseline) {
            write = std::filesystem::last_write_time(file, ec).time_since_epoch().count();
            if (ec) return;
            size = std::filesystem::file_size(file, ec);
            if (ec) return;
        }

        const Snapshot snapshot{ static_cast<std::uint64_t>(write), size };
        found = m_Snapshots.find(pathKey);
        const bool isNew = found == m_Snapshots.end();
        const bool changed = !isNew && (found->second.writeTime != snapshot.writeTime || found->second.size != snapshot.size);
        m_Snapshots[pathKey] = snapshot;
        if (!isNew && !changed) return;
        const auto extension = ToLower(file.extension().string());
        if (extension == ".xml") {
            if (!baseline) changedXml.push_back(file);
            return;
        }
        if (extension != ".ytd" && extension != ".ydd") return;
        std::string source;
        std::string key;
        if (!ResolveAsset(file, m_Paths.OverridesDirectory, source, key) || m_Quarantine.contains(key)) return;
        Override existing;
        bool exists = false;
        {
            std::scoped_lock lock(m_Mutex);
            const auto indexed = m_OverrideIndex.find(key);
            if (indexed != m_OverrideIndex.end()) {
                existing = m_Overrides[indexed->second];
                exists = true;
            }
        }
        if (exists && existing.file != file.generic_string()) {
            Core::Logger::Instance().Warning(Core::LogChannel::Reload,
                LANG("aynı slot için yeni kaynak atlandı: %s -> %s (kullanılan: %s)",
                    "new duplicate source skipped: %s -> %s (active: %s)"),
                source.c_str(), key.c_str(), DisplayPath(existing.file).c_str());
            return;
        }
        if (!exists) {
            if (!ResourceAudit::IsUnsafe(file, key, baseline)) operations.push_back({ LiveOperation::Kind::Register, {key, file.generic_string()} });
        } else if (changed && existing.handle && (existing.handle >> 16) == 0 && !ResourceAudit::IsUnsafe(file, key)) {
            operations.push_back({ LiveOperation::Kind::Restat, std::move(existing) });
        }
    }

    void OverrideService::Rescan(bool baseline, std::vector<std::filesystem::path>& changedXml, std::vector<LiveOperation>& operations)
    {
        std::error_code ec;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(m_Paths.OverridesDirectory, ec)) {
            if (!entry.is_regular_file()) continue;
            ProcessPath(entry.path(), baseline, changedXml, operations);
        }
    }

    void OverrideService::WriteJournal(const std::vector<LiveOperation>& operations)
    {
        std::ofstream output(m_Paths.InflightFile, std::ios::trunc);
        for (const auto& operation : operations) output << operation.value.slot << '\n';
    }

    void OverrideService::Submit(std::vector<LiveOperation>& operations)
    {
        for (int i = 0; m_OperationsPending && i < 200; ++i) Sleep(50);
        if (m_OperationsPending) return;
        m_JournalClearAt.store(GetTickCount64() + 30000);
        WriteJournal(operations);
        {
            std::scoped_lock lock(m_Mutex);
            for (auto& operation : operations) m_OperationQueue.push_back(std::move(operation));
        }
        m_OperationsPending = true;
    }

    DWORD WINAPI OverrideService::WatcherThunk(void* context)
    {
        static_cast<OverrideService*>(context)->WatcherLoop();
        return 0;
    }

    void OverrideService::WatcherLoop()
    {
        const HANDLE directory = CreateFileW(m_Paths.OverridesDirectory.c_str(), FILE_LIST_DIRECTORY,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (directory == INVALID_HANDLE_VALUE) return;
        m_WatcherDirectory = directory;
        const bool pump = InstallMainThreadPump();
        std::vector<std::filesystem::path> xml;
        std::vector<LiveOperation> operations;
        Rescan(true, xml, operations);
        if (pump && !operations.empty()) Submit(operations);
        Core::Logger::Instance().Info(Core::LogChannel::Reload,
            LANG("dosya izleyici başladı; çalışma modu: %s", "file watcher started; mode: %s"), pump ? LANG("tam", "full") : LANG("yalnızca yerleşim", "placement only"));
        std::vector<std::uint8_t> buffer(64 * 1024);
        while (!m_Stopping) {
            DWORD received{};
            const BOOL watched = ReadDirectoryChangesW(directory, buffer.data(), static_cast<DWORD>(buffer.size()), TRUE,
                FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_SIZE,
                &received, nullptr, nullptr);
            if (!watched || m_Stopping) break;
            xml.clear(); operations.clear();
            if (!received) {
                Rescan(false, xml, operations);
            } else {
                std::unordered_set<std::wstring> changed;
                for (DWORD offset = 0;;) {
                    const auto notify = reinterpret_cast<FILE_NOTIFY_INFORMATION*>(buffer.data() + offset);
                    changed.emplace(notify->FileName, notify->FileNameLength / sizeof(wchar_t));
                    if (!notify->NextEntryOffset) break;
                    offset += notify->NextEntryOffset;
                }
                for (const auto& relative : changed) {
                    const auto path = m_Paths.OverridesDirectory / relative;
                    std::error_code ec;
                    if (std::filesystem::is_directory(path, ec)) {
                        for (const auto& entry : std::filesystem::recursive_directory_iterator(path, ec))
                            if (entry.is_regular_file()) ProcessPath(entry.path(), false, xml, operations);
                    } else ProcessPath(path, false, xml, operations);
                }
            }
            if (pump && !operations.empty()) Submit(operations);
            if (m_Placement) for (const auto& file : xml) m_Placement->Reload(file);
        }
        if (m_WatcherDirectory.exchange(INVALID_HANDLE_VALUE) == directory) CloseHandle(directory);
    }

    void OverrideService::Tick()
    {
        auto journalClearAt = m_JournalClearAt.load();
        if (journalClearAt && GetTickCount64() >= journalClearAt && !m_OperationsPending) {
            std::error_code ec;
            std::filesystem::remove(m_Paths.InflightFile, ec);
            m_JournalClearAt.compare_exchange_strong(journalClearAt, 0);
        }
        if (!m_WatcherStarted && !m_Disabled && m_IdsReady) {
            m_WatcherStarted = true;
            const HANDLE thread = CreateThread(nullptr, 0, WatcherThunk, this, 0, nullptr);
            if (thread) CloseHandle(thread);
            else m_WatcherStarted = false;
        }
        if (m_Disabled || !m_IdsReady || !m_Manager || !m_Manager->entries) return;
        std::scoped_lock lock(m_Mutex);
        if (m_Overrides.empty()) return;
        constexpr std::size_t checksPerTick = 256;
        const auto checks = (std::min)(checksPerTick, m_Overrides.size());
        for (std::size_t checked = 0; checked < checks; ++checked) {
            auto& value = m_Overrides[m_VerifyCursor];
            m_VerifyCursor = (m_VerifyCursor + 1) % m_Overrides.size();
            if (!value.handle || value.id >= static_cast<std::uint32_t>(m_Manager->entryCount)) continue;
            auto& entry = m_Manager->entries[value.id];
            if (entry.handle == value.handle) continue;
            if ((entry.flags & 3) >= 2) continue;
            const auto old = entry.handle;
            entry.handle = value.handle;
            if (++m_Reclaims <= 60) Core::Logger::Instance().Trace(Core::LogChannel::Streaming,
                LANG("slot sahipliği korundu: %s, %08x -> %08x", "slot ownership restored: %s, %08x -> %08x"), value.slot.c_str(), old, value.handle);
        }
    }

    void OverrideService::Shutdown()
    {
        m_Stopping = true;
        const HANDLE directory = m_WatcherDirectory.exchange(INVALID_HANDLE_VALUE);
        if (directory != INVALID_HANDLE_VALUE) {
            CancelIoEx(directory, nullptr);
            CloseHandle(directory);
        }
        std::error_code ec;
        std::filesystem::remove(m_Paths.InflightFile, ec);
    }
}