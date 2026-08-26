#pragma once

#define PROJECT_NAME    "AndromedaFX"
#define PROJECT_VERSION "1.0.0"
#define PROJECT_VERSION_NUMBER 1,0,0,0
#define PROJECT_FILENAME "AndromedaFX.asi"
#define PROJECT_DESCRIPTION "Client-side asset streaming extension for FiveM"

#define CONSOLE_ENABLED 0
#define TRACE_LOGGING_ENABLED 0

#define UPDATE_CHECK_ENABLED 1
#define UPDATE_GITHUB_OWNER "inmymind0"
#define UPDATE_GITHUB_REPOSITORY "AndromedaFX"
#define UPDATE_CHECK_MARKER "_NO_UPDATE_CHECK"

#if CONSOLE_ENABLED != 0 && CONSOLE_ENABLED != 1
    #error CONSOLE_ENABLED must be 0 or 1
#endif

#if TRACE_LOGGING_ENABLED != 0 && TRACE_LOGGING_ENABLED != 1
    #error TRACE_LOGGING_ENABLED must be 0 or 1
#endif

#define TR 1
#define EN 0

#define LANGUAGE TR

#if LANGUAGE == TR
    #define LANG(TR_TEXT, EN_TEXT) TR_TEXT
#elif LANGUAGE == EN
    #define LANG(TR_TEXT, EN_TEXT) EN_TEXT
#else
    #error LANGUAGE must be TR or EN
#endif
