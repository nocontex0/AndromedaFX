#include "core/Logger.h"
#include "core/Console.h"

namespace Andromeda::Core {

    Logger& Logger::Instance()
    {
        static Logger logger;
        return logger;
    }

    void Logger::Initialize(const std::filesystem::path& file)
    {
        std::scoped_lock lock(m_Mutex);
        if (m_File) {
            std::fclose(m_File);
            m_File = nullptr;
        }
        m_Path = file;
        auto previous = m_Path;
        previous += L".old";
        MoveFileExW(m_Path.c_str(), previous.c_str(), MOVEFILE_REPLACE_EXISTING);
        DeleteFileW(m_Path.c_str());
        const HANDLE nativeFile = CreateFileW(m_Path.c_str(), FILE_APPEND_DATA,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (nativeFile == INVALID_HANDLE_VALUE) return;
        const int descriptor = _open_osfhandle(reinterpret_cast<std::intptr_t>(nativeFile), _O_APPEND | _O_TEXT);
        if (descriptor == -1) {
            CloseHandle(nativeFile);
            return;
        }
        m_File = _fdopen(descriptor, "a");
        if (m_File) {
            static char buffer[64 * 1024];
            std::setvbuf(m_File, buffer, _IOFBF, sizeof(buffer));
            m_LastFlush = GetTickCount64();
            m_Dirty = false;
        } else {
            _close(descriptor);
        }
    }

    void Logger::Shutdown()
    {
        std::scoped_lock lock(m_Mutex);
        if (!m_File) return;
        std::fflush(m_File);
        std::fclose(m_File);
        m_File = nullptr;
        m_Dirty = false;
    }

    void Logger::Flush()
    {
        std::scoped_lock lock(m_Mutex);
        if (!m_File || !m_Dirty) return;
        std::fflush(m_File);
        m_LastFlush = GetTickCount64();
        m_Dirty = false;
    }

    const char* Logger::GetLevelName(LogLevel Level)
    {
        switch (Level) {
        case LogLevel::Trace:   return "TRACE";
        case LogLevel::Info:    return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error:   return "ERROR";
        }
        return "INFO";
    }

    const char* Logger::GetChannelName(LogChannel Channel)
    {
        switch (Channel) {
        case LogChannel::Core:          return "Core";
        case LogChannel::Streaming:     return "Streaming";
        case LogChannel::Reload:        return "Reload";
        case LogChannel::Placement:     return "Placement";
        case LogChannel::TextureBudget: return "TextureBudget";
        case LogChannel::Safety:        return "Safety";
        case LogChannel::Update:        return "Update";
        }
        return "Core";
    }

    void Logger::Write(LogLevel Level, LogChannel Channel, const char* Format, va_list Arguments)
    {
        std::scoped_lock lock(m_Mutex);
        if (!m_File) return;

        SYSTEMTIME time{};
        GetLocalTime(&time);

        va_list consoleArguments;
        va_copy(consoleArguments, Arguments);

        std::fprintf(m_File, "[%04u-%02u-%02u %02u:%02u:%02u] [%s] [%s] ",
            time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond,
            GetLevelName(Level), GetChannelName(Channel));
        std::vfprintf(m_File, Format, Arguments);
        std::fputc('\n', m_File);
        m_Dirty = true;

        const auto now = GetTickCount64();
        if (Level == LogLevel::Warning || Level == LogLevel::Error || now - m_LastFlush >= 1000) {
            std::fflush(m_File);
            m_LastFlush = now;
            m_Dirty = false;
        }

        if (Console::Ready()) {
            std::fprintf(stdout, "[%04u-%02u-%02u %02u:%02u:%02u] [%s] [%s] ",
                time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond,
                GetLevelName(Level), GetChannelName(Channel));
            std::vfprintf(stdout, Format, consoleArguments);
            std::fputc('\n', stdout);
            std::fflush(stdout);
        }

        va_end(consoleArguments);
    }

    void Logger::Trace(LogChannel Channel, const char* Format, ...)
    {
#if TRACE_LOGGING_ENABLED
        va_list Arguments;
        va_start(Arguments, Format);
        Write(LogLevel::Trace, Channel, Format, Arguments);
        va_end(Arguments);
#else
        (void)Channel;
        (void)Format;
#endif
    }

    void Logger::Info(LogChannel Channel, const char* Format, ...)
    {
        va_list Arguments;
        va_start(Arguments, Format);
        Write(LogLevel::Info, Channel, Format, Arguments);
        va_end(Arguments);
    }

    void Logger::Warning(LogChannel Channel, const char* Format, ...)
    {
        va_list Arguments;
        va_start(Arguments, Format);
        Write(LogLevel::Warning, Channel, Format, Arguments);
        va_end(Arguments);
    }

    void Logger::Error(LogChannel Channel, const char* Format, ...)
    {
        va_list Arguments;
        va_start(Arguments, Format);
        Write(LogLevel::Error, Channel, Format, Arguments);
        va_end(Arguments);
    }
}