#include "Settings.h"
#include "PluginInterface.h"
#include "Notepad_plus_msgs.h"

#include <windows.h>

// nppData 定義於 PluginDefinition.cpp
extern NppData nppData;

ZhConvertSettings g_settings;

static const wchar_t kIniFileName[] = L"ZhConvert.ini";
static const wchar_t kSection[] = L"ZhConvert";

std::wstring getSettingsIniPath()
{
    wchar_t buffer[MAX_PATH] = { 0 };
    ::SendMessage(nppData._nppHandle, NPPM_GETPLUGINSCONFIGDIR, MAX_PATH, (LPARAM)buffer);

    std::wstring path(buffer);
    path += L"\\";
    path += kIniFileName;
    return path;
}

void loadSettings()
{
    std::wstring iniPath = getSettingsIniPath();
    const wchar_t* path = iniPath.c_str();

    g_settings.cleanUpText = ::GetPrivateProfileIntW(kSection, L"CleanUpText", g_settings.cleanUpText ? 1 : 0, path) != 0;
    g_settings.ensureNewlineAtEof = ::GetPrivateProfileIntW(kSection, L"EnsureNewlineAtEof", g_settings.ensureNewlineAtEof ? 1 : 0, path) != 0;
    g_settings.trimTrailingWhiteSpaces = ::GetPrivateProfileIntW(kSection, L"TrimTrailingWhiteSpaces", g_settings.trimTrailingWhiteSpaces ? 1 : 0, path) != 0;
    g_settings.timeoutMs = (int)::GetPrivateProfileIntW(kSection, L"TimeoutMs", g_settings.timeoutMs, path);
    g_settings.maxRetries = (int)::GetPrivateProfileIntW(kSection, L"MaxRetries", g_settings.maxRetries, path);
}

void saveSettings()
{
    std::wstring iniPath = getSettingsIniPath();
    const wchar_t* path = iniPath.c_str();

    ::WritePrivateProfileStringW(kSection, L"CleanUpText", g_settings.cleanUpText ? L"1" : L"0", path);
    ::WritePrivateProfileStringW(kSection, L"EnsureNewlineAtEof", g_settings.ensureNewlineAtEof ? L"1" : L"0", path);
    ::WritePrivateProfileStringW(kSection, L"TrimTrailingWhiteSpaces", g_settings.trimTrailingWhiteSpaces ? L"1" : L"0", path);
    ::WritePrivateProfileStringW(kSection, L"TimeoutMs", std::to_wstring(g_settings.timeoutMs).c_str(), path);
    ::WritePrivateProfileStringW(kSection, L"MaxRetries", std::to_wstring(g_settings.maxRetries).c_str(), path);
}
