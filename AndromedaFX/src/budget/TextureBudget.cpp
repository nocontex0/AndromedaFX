#include "budget/TextureBudget.h"
#include "core/Logger.h"
#include "core/memory/PatternScanner.h"
#include "includes/Signatures.h"

namespace Andromeda::Budget {

    TextureBudget::TextureBudget(Core::Memory::PatternScanner& scanner, std::filesystem::path configuration)
        : m_Scanner(scanner), m_Configuration(std::move(configuration)) {}

    constexpr std::uint64_t TextureBudget::ChooseAutomatic(std::uint64_t available, std::uint64_t current) noexcept
    {
        if (!available) return 0;
        const auto reserve = (std::max)(available / 8, 2ull << 30);
        if (available <= reserve) return 0;
        const auto target = (available - reserve) & ~((256ull << 20) - 1);
        return target > current ? target : 0;
    }

    bool TextureBudget::TableIsSane(std::uint64_t* table, std::uint64_t& current) noexcept
    {
        __try {
            for (int row = 0; row < 80; row += 4) {
                const auto full = table[row + 3];
                if (full != table[row + 2] || full < (1ull << 30) || full >(48ull << 30) || table[row] >= full) return false;
            }
            current = table[3];
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    void TextureBudget::Locate()
    {
        auto match = m_Scanner.Find(TEXTURE_BUDGET_TABLE_SIG);
        auto table = match ? reinterpret_cast<std::uint64_t*>(Core::Memory::PatternScanner::ResolveRip(match + 6)) : nullptr;
        if (table && TableIsSane(table, m_Current)) m_Table = table;
        else Core::Logger::Instance().Warning(Core::LogChannel::TextureBudget,
            LANG("bellek tablosu %s; özellik kapatıldı", "memory table %s; feature disabled"),
            match ? LANG("doğrulamadan geçemedi", "failed validation") : LANG("bulunamadı", "was not found"));

        FILE* file = nullptr;
        if (_wfopen_s(&file, m_Configuration.c_str(), L"rb") == 0 && file) {
            char value[32]{};
            std::fread(value, 1, sizeof(value) - 1, file);
            std::fclose(file);
            const double parsed = std::strtod(value, nullptr);
            if (parsed == 0.0 || (parsed >= 1.0 && parsed <= 48.0)) m_Requested = parsed;
            else {
                m_Requested = 0.0;
                Core::Logger::Instance().Warning(Core::LogChannel::TextureBudget,
                    LANG("_budget.txt 0 veya 1 ile 48 arasında bir değer içermeli; otomatik seçim için dosyayı silin", "_budget.txt must contain 0 or a value from 1 to 48; remove it for automatic selection"));
            }
        }
    }

    void TextureBudget::ProbeAdapter()
    {
        using CreateFactory = HRESULT(WINAPI*)(REFIID, void**);
        wchar_t system[MAX_PATH]{};
        const UINT length = GetSystemDirectoryW(system, MAX_PATH);
        if (!length || length >= MAX_PATH) return;
        std::filesystem::path dxgiPath = std::filesystem::path(system) / L"dxgi.dll";
        const HMODULE dxgi = LoadLibraryW(dxgiPath.c_str());
        if (!dxgi) return;
        const auto create = reinterpret_cast<CreateFactory>(GetProcAddress(dxgi, "CreateDXGIFactory1"));
        if (!create) return;

        IDXGIFactory1* factory = nullptr;
        if (FAILED(create(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory))) || !factory) return;
        IDXGIAdapter1* best = nullptr;
        for (UINT index = 0;; ++index) {
            IDXGIAdapter1* adapter = nullptr;
            if (factory->EnumAdapters1(index, &adapter) != S_OK) break;
            DXGI_ADAPTER_DESC1 description{};
            if (SUCCEEDED(adapter->GetDesc1(&description)) && !(description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) && description.DedicatedVideoMemory > m_Dedicated) {
                m_Dedicated = description.DedicatedVideoMemory;
                if (best) best->Release();
                best = adapter;
            }
            else adapter->Release();
        }
        if (best) {
            IDXGIAdapter3* adapter3 = nullptr;
            if (SUCCEEDED(best->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&adapter3))) && adapter3) {
                DXGI_QUERY_VIDEO_MEMORY_INFO info{};
                if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info))) m_Available = info.Budget;
                adapter3->Release();
            }
            best->Release();
        }
        factory->Release();
    }

    void TextureBudget::Decide()
    {
        if (!m_Table || m_Requested == 0.0) return;
        ProbeAdapter();
        if (m_Requested > 0.0) {
            m_Target = static_cast<std::uint64_t>(m_Requested * 1073741824.0);
            if (m_Dedicated && m_Target > m_Dedicated) m_Target = m_Dedicated;
            if (m_Target <= m_Current) m_Target = 0;
        }
        else {
            auto cap = m_Available;
            if (!cap || (m_Dedicated && cap > m_Dedicated)) cap = m_Dedicated;
            m_Target = ChooseAutomatic(cap, m_Current);
        }
        if (m_Target) Core::Logger::Instance().Info(Core::LogChannel::TextureBudget,
            LANG("limit %.1f GiB değerinden %.1f GiB değerine çıkarıldı (VRAM %.1f GiB, Windows kullanılabilir %.1f GiB)", "limit raised from %.1f GiB to %.1f GiB (VRAM %.1f GiB, Windows available %.1f GiB)"),
            m_Current / 1073741824.0, m_Target / 1073741824.0, m_Dedicated / 1073741824.0, m_Available / 1073741824.0);
        else Core::Logger::Instance().Info(Core::LogChannel::TextureBudget,
            LANG("oyunun mevcut %.1f GiB limiti korundu", "kept the game's current %.1f GiB limit"), m_Current / 1073741824.0);
    }

    void TextureBudget::InitializeOffLoaderLock() noexcept
    {
        __try { Decide(); }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            m_Target = 0;
            Core::Logger::Instance().Error(Core::LogChannel::TextureBudget,
                LANG("ekran kartı sorgusu hata verdi; özellik kapatıldı", "GPU query failed; feature disabled"));
        }
    }

    void TextureBudget::WriteTable()
    {
        if (m_Table[3] == m_Target) return;
        const auto old = m_Table[3];
        for (int row = 0; row < 80; row += 4) {
            m_Table[row] = m_Target / 2;
            m_Table[row + 1] = static_cast<std::uint64_t>(m_Target / 1.5);
            m_Table[row + 2] = m_Target;
            m_Table[row + 3] = m_Target;
        }
        if (++m_Writes <= 10) Core::Logger::Instance().Trace(Core::LogChannel::TextureBudget,
            LANG("oyunun değiştirdiği limit tekrar uygulandı: %.1f -> %.1f GiB", "restored the limit after the game changed it: %.1f -> %.1f GiB"), old / 1073741824.0, m_Target / 1073741824.0);
    }

    void TextureBudget::Tick() noexcept
    {
        if (!m_Table || !m_Target || m_Faulted) return;
        __try { WriteTable(); }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            m_Faulted = true;
            Core::Logger::Instance().Error(Core::LogChannel::TextureBudget,
                LANG("bellek tablosuna yazılamadı; özellik kapatıldı", "could not write the memory table; feature disabled"));
        }
    }
}