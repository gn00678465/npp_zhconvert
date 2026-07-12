//this file is part of notepad++
//Copyright (C)2022 Don HO <don.h@free.fr>
//
//This program is free software; you can redistribute it and/or
//modify it under the terms of the GNU General Public License
//as published by the Free Software Foundation; either
//version 2 of the License, or (at your option) any later version.
//
//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.
//
//You should have received a copy of the GNU General Public License
//along with this program; if not, write to the Free Software
//Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include "PluginDefinition.h"
#include "menuCmdID.h"
#include "ZhConvertClient.h"
#include "Settings.h"
#include "SettingsDlg.h"

#include <windows.h>
#include <string>
#include <vector>

//
// The plugin data that Notepad++ needs
//
FuncItem funcItem[nbFunc];

//
// The data of Notepad++ that you can use in your plugin commands
//
NppData nppData;

//
// Plugin module HINSTANCE, needed to load dialog resources
//
HINSTANCE g_hInst = NULL;

//
// Initialize your plugin data here
// It will be called while plugin loading
void pluginInit(HANDLE hModule)
{
    g_hInst = (HINSTANCE)hModule;
}

//
// Here you can do the clean up, save the parameters (if any) for the next session
//
void pluginCleanUp()
{
}

//
// Initialization of your plugin commands
// You should fill your plugins commands here
void commandMenuInit()
{
    loadSettings();

    //--------------------------------------------//
    //-- STEP 3. CUSTOMIZE YOUR PLUGIN COMMANDS --//
    //--------------------------------------------//
    // with function :
    // setCommand(int index,                      // zero based number to indicate the order of command
    //            TCHAR *commandName,             // the command name that you want to see in plugin menu
    //            PFUNCPLUGINCMD functionPointer, // the symbol of function (function pointer) associated with this command. The body should be defined below. See Step 4.
    //            ShortcutKey *shortcut,          // optional. Define a shortcut to trigger this command
    //            bool check0nInit                // optional. Make this menu item be checked visually
    //            );
    setCommand(0, TEXT("繁體化"), convertTraditional, NULL, false);
    setCommand(1, TEXT("簡體化"), convertSimplified, NULL, false);
    setCommand(2, TEXT("台灣化"), convertTaiwan, NULL, false);
    setCommand(3, TEXT("中國化"), convertChina, NULL, false);
    setCommand(4, TEXT("香港化"), convertHongkong, NULL, false);
    setCommand(5, TEXT("設定..."), openSettings, NULL, false);
    setCommand(6, TEXT("關於"), showAbout, NULL, false);
}

//
// Here you can do the clean up (especially for the shortcut)
//
void commandMenuCleanUp()
{
	// Don't forget to deallocate your shortcut here
}


//
// This function help you to initialize your plugin commands
//
bool setCommand(size_t index, TCHAR *cmdName, PFUNCPLUGINCMD pFunc, ShortcutKey *sk, bool check0nInit) 
{
    if (index >= nbFunc)
        return false;

    if (!pFunc)
        return false;

    lstrcpy(funcItem[index]._itemName, cmdName);
    funcItem[index]._pFunc = pFunc;
    funcItem[index]._init2Check = check0nInit;
    funcItem[index]._pShKey = sk;

    return true;
}

//----------------------------------------------//
//-- STEP 4. DEFINE YOUR ASSOCIATED FUNCTIONS --//
//----------------------------------------------//

// 繁化姬 maxPostBodyBytes：request body（UTF-8 位元組數）上限。
static const size_t kMaxConvertTextBytes = 2000000;

// UTF-8 -> UTF-16，供 MessageBox 顯示 API 回傳的錯誤訊息。
static std::wstring utf8ToWide(const std::string& s)
{
    if (s.empty())
        return std::wstring();
    int wideLen = ::MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), NULL, 0);
    if (wideLen <= 0)
        return std::wstring();
    std::wstring w(wideLen, L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], wideLen);
    return w;
}

// RAII 等待游標：同步呼叫 API 期間顯示沙漏，結束後還原原本游標。
class WaitCursor
{
public:
    WaitCursor() : _prev(::SetCursor(::LoadCursor(NULL, IDC_WAIT))) {}
    ~WaitCursor() { ::SetCursor(_prev); }
    WaitCursor(const WaitCursor&) = delete;
    WaitCursor& operator=(const WaitCursor&) = delete;
private:
    HCURSOR _prev;
};

static void showConvertError(const ZhConvertResult& r)
{
    std::wstring msg;
    UINT icon = MB_ICONWARNING;
    switch (r.kind)
    {
    case ZhConvertErrorKind::HttpServer:
        msg = TEXT("繁化姬伺服器暫時異常，請稍後再試。");
        break;
    case ZhConvertErrorKind::Network:
        msg = TEXT("無法連線到繁化姬伺服器，請檢查網路連線後再試。");
        break;
    case ZhConvertErrorKind::Parse:
        msg = TEXT("伺服器回應格式無法解析。");
        icon = MB_ICONERROR;
        break;
    case ZhConvertErrorKind::ApiError:
    case ZhConvertErrorKind::HttpClient:
    default:
        msg = utf8ToWide(r.error);
        icon = MB_ICONERROR;
        break;
    }
    ::MessageBox(NULL, msg.c_str(), TEXT("ZhConvert"), MB_OK | icon);
}

static void convertWith(const char* converter)
{
    int which = -1;
    ::SendMessage(nppData._nppHandle, NPPM_GETCURRENTSCINTILLA, 0, (LPARAM)&which);
    if (which == -1)
        return;
    HWND curScintilla = (which == 0) ? nppData._scintillaMainHandle : nppData._scintillaSecondHandle;

    Sci_Position selStart = (Sci_Position)::SendMessage(curScintilla, SCI_GETSELECTIONSTART, 0, 0);
    Sci_Position selEnd   = (Sci_Position)::SendMessage(curScintilla, SCI_GETSELECTIONEND, 0, 0);
    bool hasSelection = (selStart != selEnd);

    std::string text;
    if (hasSelection)
    {
        if ((size_t)(selEnd - selStart) > kMaxConvertTextBytes)
        {
            ::MessageBox(NULL, TEXT("文字過長（超過 2MB），請分段轉換"), TEXT("ZhConvert"), MB_OK | MB_ICONWARNING);
            return;
        }

        // SCI_GETSELTEXT 以 NULL 緩衝區呼叫時的回傳長度是否包含結尾 NUL 依 Scintilla
        // 版本而異，故緩衝區多配置 1 byte 以確保安全，並改以 NUL 結尾字串取內容。
        int required = (int)::SendMessage(curScintilla, SCI_GETSELTEXT, 0, 0);
        if (required <= 0)
            return;

        std::vector<char> buf((size_t)required + 1, '\0');
        ::SendMessage(curScintilla, SCI_GETSELTEXT, 0, (LPARAM)buf.data());
        text = buf.data();
    }
    else
    {
        Sci_Position docLen = (Sci_Position)::SendMessage(curScintilla, SCI_GETLENGTH, 0, 0);
        if (docLen <= 0)
            return;

        if ((size_t)docLen > kMaxConvertTextBytes)
        {
            ::MessageBox(NULL, TEXT("文字過長（超過 2MB），請分段轉換"), TEXT("ZhConvert"), MB_OK | MB_ICONWARNING);
            return;
        }

        std::vector<char> buf((size_t)docLen + 1, '\0');
        ::SendMessage(curScintilla, SCI_GETTEXT, (WPARAM)(docLen + 1), (LPARAM)buf.data());
        text.assign(buf.data(), (size_t)docLen);
    }

    if (text.empty())
        return;

    WaitCursor waitCursor;
    ZhConvertOptions opt;
    opt.cleanUpText = g_settings.cleanUpText;
    opt.ensureNewlineAtEof = g_settings.ensureNewlineAtEof;
    opt.trimTrailingWhiteSpaces = g_settings.trimTrailingWhiteSpaces;
    opt.timeoutMs = g_settings.timeoutMs;
    opt.maxRetries = g_settings.maxRetries;
    ZhConvertResult r = zhc::convert(text, converter, opt);

    if (r.ok)
    {
        ::SendMessage(curScintilla, SCI_BEGINUNDOACTION, 0, 0);
        if (hasSelection)
            ::SendMessage(curScintilla, SCI_REPLACESEL, 0, (LPARAM)r.text.c_str());
        else
            ::SendMessage(curScintilla, SCI_SETTEXT, 0, (LPARAM)r.text.c_str());
        ::SendMessage(curScintilla, SCI_ENDUNDOACTION, 0, 0);
    }
    else
    {
        showConvertError(r);
    }
}
void convertTraditional() { convertWith("Traditional"); }
void convertSimplified()  { convertWith("Simplified"); }
void convertTaiwan()      { convertWith("Taiwan"); }
void convertChina()       { convertWith("China"); }
void convertHongkong()    { convertWith("Hongkong"); }
void openSettings()       { showSettingsDialog(); }
void showAbout()          { ::MessageBox(NULL, TEXT("ZhConvert - 繁簡轉換 plugin"), TEXT("關於 ZhConvert"), MB_OK); }
