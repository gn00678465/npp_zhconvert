#include "SettingsDlg.h"
#include "SettingsDlgResource.h"
#include "Settings.h"
#include "PluginDefinition.h"

#include <windows.h>
#include <algorithm>

extern NppData nppData;

static const int kMinTimeoutMs = 1000;
static const int kMaxTimeoutMs = 120000;
static const int kMinRetries = 0;
static const int kMaxRetries = 10;

static INT_PTR CALLBACK SettingsDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);

    switch (message)
    {
    case WM_INITDIALOG:
        ::CheckDlgButton(hDlg, IDC_CHK_CLEANUP, g_settings.cleanUpText ? BST_CHECKED : BST_UNCHECKED);
        ::CheckDlgButton(hDlg, IDC_CHK_EOFNL, g_settings.ensureNewlineAtEof ? BST_CHECKED : BST_UNCHECKED);
        ::CheckDlgButton(hDlg, IDC_CHK_TRIMWS, g_settings.trimTrailingWhiteSpaces ? BST_CHECKED : BST_UNCHECKED);
        ::SetDlgItemInt(hDlg, IDC_EDIT_TIMEOUT, (UINT)g_settings.timeoutMs, FALSE);
        ::SetDlgItemInt(hDlg, IDC_EDIT_RETRIES, (UINT)g_settings.maxRetries, FALSE);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
        {
            g_settings.cleanUpText = (::IsDlgButtonChecked(hDlg, IDC_CHK_CLEANUP) == BST_CHECKED);
            g_settings.ensureNewlineAtEof = (::IsDlgButtonChecked(hDlg, IDC_CHK_EOFNL) == BST_CHECKED);
            g_settings.trimTrailingWhiteSpaces = (::IsDlgButtonChecked(hDlg, IDC_CHK_TRIMWS) == BST_CHECKED);

            BOOL translated = FALSE;
            int timeoutMs = (int)::GetDlgItemInt(hDlg, IDC_EDIT_TIMEOUT, &translated, FALSE);
            if (!translated)
                timeoutMs = g_settings.timeoutMs;
            g_settings.timeoutMs = std::clamp(timeoutMs, kMinTimeoutMs, kMaxTimeoutMs);

            translated = FALSE;
            int maxRetries = (int)::GetDlgItemInt(hDlg, IDC_EDIT_RETRIES, &translated, FALSE);
            if (!translated)
                maxRetries = g_settings.maxRetries;
            g_settings.maxRetries = std::clamp(maxRetries, kMinRetries, kMaxRetries);

            saveSettings();
            ::EndDialog(hDlg, IDOK);
            return TRUE;
        }
        case IDCANCEL:
            ::EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;

    case WM_CLOSE:
        ::EndDialog(hDlg, IDCANCEL);
        return TRUE;

    default:
        return FALSE;
    }
}

void showSettingsDialog()
{
    ::DialogBoxParamW(g_hInst, MAKEINTRESOURCEW(IDD_ZHCONVERT_SETTINGS), nppData._nppHandle, SettingsDlgProc, 0);
}
