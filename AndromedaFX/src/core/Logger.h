#pragma once

#include "includes/Includes.h"

namespace Andromeda::Core {

    enum class LogLevel {
        Trace,
        Info,
        Warning,
        Error
    };

    enum class LogChannel {
        Core,
        Streaming,
        Reload,
        Placement,
        TextureBudget,
        Safety,
        Update
    };

    class Logger final {
    public:
        static Logger& Instance();

        void Initialize(const std::filesystem::path& File);
        void Flush();
        void Shutdown();
        void Trace(LogChannel Channel, const char* Format, ...);
        void Info(LogChannel Channel, const char* Format, ...);
        void Warning(LogChannel Channel, const char* Format, ...);
        void Error(LogChannel Channel, const char* Format, ...);
        const std::filesystem::path& Path() const noexcept { return m_Path; }

    private:
        Logger() = default;
        void Write(LogLevel Level, LogChannel Channel, const char* Format, va_list Arguments);
        static const char* GetLevelName(LogLevel Level);
        static const char* GetChannelName(LogChannel Channel);

        std::filesystem::path m_Path;
        FILE* m_File{};
        ULONGLONG m_LastFlush{};
        bool m_Dirty{};
        std::mutex m_Mutex;
    };
}