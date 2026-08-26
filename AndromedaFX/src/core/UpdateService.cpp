#include "core/UpdateService.h"
#include "core/Logger.h"
#include "core/Paths.h"

namespace Andromeda::Core {

    namespace {

        class InternetHandle final {
        public:
            explicit InternetHandle(HINTERNET Handle = nullptr) : m_Handle(Handle) {}
            ~InternetHandle() { if (m_Handle) WinHttpCloseHandle(m_Handle); }
            operator HINTERNET() const { return m_Handle; }

        private:
            HINTERNET m_Handle;
        };

    }

    UpdateService::UpdateService(const Paths& paths)
        : m_OffMarker(paths.OffMarker), m_UpdateCheckMarker(paths.UpdateCheckMarker)
    {}

    void UpdateService::Start()
    {
#if UPDATE_CHECK_ENABLED
        if (UPDATE_GITHUB_OWNER[0] == '\0' || UPDATE_GITHUB_REPOSITORY[0] == '\0') {
            Logger::Instance().Trace(LogChannel::Update,
                LANG("GitHub deposu ayarlanmadığı için güncelleme kontrolü kapalı", "update check is disabled because the GitHub repository is not configured"));
            return;
        }

        HANDLE thread = CreateThread(nullptr, 0, ThreadEntry, this, 0, nullptr);
        if (thread) CloseHandle(thread);
        else Logger::Instance().Warning(LogChannel::Update,
            LANG("güncelleme kontrolü başlatılamadı", "update check could not be started"));
#endif
    }

    DWORD WINAPI UpdateService::ThreadEntry(void* context)
    {
        static_cast<UpdateService*>(context)->Check();
        return 0;
    }

    std::wstring UpdateService::ToWide(std::string_view text)
    {
        return std::wstring(text.begin(), text.end());
    }

    int UpdateService::CompareVersions(std::string_view left, std::string_view right)
    {
        unsigned values[2][3]{};
        const std::string versions[] = { std::string(left), std::string(right) };
        for (unsigned side = 0; side < 2; ++side) {
            const char* cursor = versions[side].c_str();
            if (*cursor == 'v' || *cursor == 'V') ++cursor;
            for (unsigned part = 0; part < 3; ++part) {
                char* end = nullptr;
                values[side][part] = std::strtoul(cursor, &end, 10);
                if (end == cursor) break;
                cursor = *end == '.' ? end + 1 : end;
            }
        }

        for (unsigned part = 0; part < 3; ++part) {
            if (values[0][part] > values[1][part]) return 1;
            if (values[0][part] < values[1][part]) return -1;
        }
        return 0;
    }

    std::string UpdateService::FindReleaseTag(const std::string& response)
    {
        const auto name = response.find("\"tag_name\"");
        if (name == std::string::npos) return {};
        const auto colon = response.find(':', name);
        const auto firstQuote = colon == std::string::npos ? std::string::npos : response.find('"', colon + 1);
        const auto lastQuote = firstQuote == std::string::npos ? std::string::npos : response.find('"', firstQuote + 1);
        if (lastQuote == std::string::npos) return {};
        return response.substr(firstQuote + 1, lastQuote - firstQuote - 1);
    }

    void UpdateService::Check()
    {
        std::error_code fileError;
        const bool pluginDisabled = std::filesystem::exists(m_OffMarker, fileError);
        fileError.clear();
        const bool updateDisabled = std::filesystem::exists(m_UpdateCheckMarker, fileError);
        if (pluginDisabled || updateDisabled) return;

        InternetHandle session(WinHttpOpen(L"AndromedaFX Update Service", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
        if (!session) return;
        WinHttpSetTimeouts(session, 5000, 5000, 5000, 5000);

        InternetHandle connection(WinHttpConnect(session, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0));
        if (!connection) return;

        const std::wstring endpoint = L"/repos/" + ToWide(UPDATE_GITHUB_OWNER) + L"/" +
            ToWide(UPDATE_GITHUB_REPOSITORY) + L"/releases/latest";
        InternetHandle request(WinHttpOpenRequest(connection, L"GET", endpoint.c_str(), nullptr,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
        if (!request) return;

        const wchar_t headers[] = L"Accept: application/vnd.github+json\r\nX-GitHub-Api-Version: 2022-11-28\r\n";
        if (!WinHttpSendRequest(request, headers, static_cast<DWORD>(-1), nullptr, 0, 0, 0) ||
            !WinHttpReceiveResponse(request, nullptr)) return;

        DWORD status = 0;
        DWORD statusSize = sizeof(status);
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX) || status != 200) return;

        std::string response;
        char buffer[4096];
        DWORD received = 0;
        while (response.size() < 131072 && WinHttpReadData(request, buffer, sizeof(buffer), &received) && received)
            response.append(buffer, received);

        const std::string latest = FindReleaseTag(response);
        if (latest.empty()) return;
        if (CompareVersions(latest, PROJECT_VERSION) <= 0) {
            Logger::Instance().Info(LogChannel::Update,
                LANG("sürüm güncel: %s", "version is current: %s"), latest.c_str());
            return;
        }

        Logger::Instance().Info(LogChannel::Update,
            LANG("yeni sürüm bulundu: %s (kurulu: %s)", "new version found: %s (installed: %s)"), latest.c_str(), PROJECT_VERSION);

        char message[384];
        _snprintf_s(message, sizeof(message), _TRUNCATE,
            LANG("AndromedaFX %s yayınlandı. Kurulu sürüm: %s.\n\nİndirme sayfası açılsın mı?\n\nBu kontrolü kapatmak için andromeda_overrides klasörüne " UPDATE_CHECK_MARKER " adlı boş bir dosya oluşturun.",
                "AndromedaFX %s is available. Installed version: %s.\n\nOpen the download page?\n\nTo disable this check, create an empty file named " UPDATE_CHECK_MARKER " in andromeda_overrides."),
            latest.c_str(), PROJECT_VERSION);

        if (MessageBoxA(nullptr, message, LANG("AndromedaFX güncellemesi", "AndromedaFX update"),
            MB_YESNO | MB_ICONINFORMATION | MB_SETFOREGROUND | MB_TOPMOST) != IDYES) return;

        const std::string releases = "https://github.com/" UPDATE_GITHUB_OWNER "/" UPDATE_GITHUB_REPOSITORY "/releases";
        ShellExecuteA(nullptr, "open", releases.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
}