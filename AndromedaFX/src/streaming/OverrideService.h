#pragma once

#include "includes/Includes.h"

namespace Andromeda::Core { struct Paths; }
namespace Andromeda::Core::Memory { class PatternScanner; }
namespace Andromeda::Placement { class PlacementService; }

namespace Andromeda::Streaming {

    struct StringHash final {
        using is_transparent = void;
        std::size_t operator()(std::string_view Value) const noexcept { return std::hash<std::string_view>{}(Value); }
    };

    struct StreamingEntry final { std::uint32_t handle{}, flags{}; };
    struct StreamingManager final { StreamingEntry* entries{}; char padding[16]{}; int entryCount{}; };

    struct Override final {
        std::string slot;
        std::string file;
        std::uint32_t id{ 0xffffffff };
        std::uint32_t handle{};
    };

    class OverrideService final {
    public:
        using RegisterRaw = std::uint32_t* (*)(std::uint32_t*, const char*, bool, const char*, bool);

        OverrideService(Core::Memory::PatternScanner& scanner, const Core::Paths& paths, std::mutex& gameDataMutex);
        ~OverrideService() = default;
        OverrideService(const OverrideService&) = delete;
        OverrideService& operator=(const OverrideService&) = delete;

        int Scan();
        bool InstallHook();
        void AttachPlacement(Placement::PlacementService* PlacementService) noexcept { m_Placement = PlacementService; }
        void Tick();
        void Shutdown();
        bool Ready() const noexcept { return m_IdsReady.load(); }

    private:
        struct Snapshot final { std::uint64_t writeTime{}, size{}; };
        struct LiveOperation final { enum class Kind { Register, Restat } kind{}; Override value; };
        using GetRawStreamer = void* (*)();
        using RawGetEntry = std::uint8_t* (*)(void*, std::uint16_t);
        using PeekMessage = BOOL(WINAPI*)(LPMSG, HWND, UINT, UINT, UINT);

        static OverrideService* s_Active;
        static std::uint32_t* HookRegister(std::uint32_t*, const char*, bool, const char*, bool);
        static BOOL WINAPI HookPeekMessage(LPMSG, HWND, UINT, UINT, UINT);
        static DWORD WINAPI WatcherThunk(void* Context);

        std::uint32_t* OnRegister(std::uint32_t*, const char*, bool, const char*, bool);
        static std::string ToLower(std::string Value);
        static bool IsAllowed(std::string_view Key);
        static std::string_view GetCollection(std::string_view Key);
        static bool ResolveAsset(const std::filesystem::path& File, const std::filesystem::path& Root,
        std::string& Source, std::string& Slot);
        std::string DisplayPath(std::string_view File) const;
        void LocateInternals();
        void ClaimAll();
        int ClaimOne(Override& Value) noexcept;
        bool Invalidate(std::uint32_t Handle) noexcept;
        bool InstallMainThreadPump();
        void DrainOperations();
        void WatcherLoop();
        void Rescan(bool Baseline, std::vector<std::filesystem::path>& ChangedXml, std::vector<LiveOperation>& Operations);
        void ProcessPath(const std::filesystem::path& File, bool Baseline, std::vector<std::filesystem::path>& ChangedXml,
            std::vector<LiveOperation>& Operations);
        static bool WaitForStableFile(const std::filesystem::path& File);
        void Submit(std::vector<LiveOperation>& Operations);
        void LoadQuarantine();
        void WriteJournal(const std::vector<LiveOperation>& Operations);

        Core::Memory::PatternScanner& m_Scanner;
        const Core::Paths& m_Paths;
        std::mutex& m_Mutex;
        Placement::PlacementService* m_Placement{};
        std::vector<Override> m_Overrides;
        std::unordered_map<std::string, std::string, StringHash, std::equal_to<>> m_Redirects;
        std::unordered_map<std::string, std::size_t, StringHash, std::equal_to<>> m_OverrideIndex;
        std::unordered_set<std::string, StringHash, std::equal_to<>> m_CollectionsSeen;
        std::unordered_set<std::string> m_Quarantine;
        std::unordered_map<std::string, Snapshot> m_Snapshots;
        std::vector<LiveOperation> m_OperationQueue;
        StreamingManager* m_Manager{};
        RegisterRaw m_OriginalRegister{};
        GetRawStreamer m_GetRawStreamer{};
        RawGetEntry m_RawGetEntry{};
        PeekMessage m_OriginalPeek{};
        DWORD m_PumpThread{};
        bool m_Disabled{}, m_Registered{}, m_CapturedFlags{}, m_Flag1{ true }, m_Flag2{ false };
        std::atomic_bool m_IdsReady{}, m_OperationsPending{}, m_WatcherStarted{}, m_Stopping{};
        std::atomic<HANDLE> m_WatcherDirectory{ INVALID_HANDLE_VALUE };
        std::size_t m_VerifyCursor{};
        long m_Reclaims{};
        std::atomic<ULONGLONG> m_JournalClearAt{};
    };
}