#pragma once
#include <string>

struct ZhConvertSettings {
    bool cleanUpText = false;
    bool ensureNewlineAtEof = false;
    bool trimTrailingWhiteSpaces = false;
    int  timeoutMs = 15000;
    int  maxRetries = 3;
};

extern ZhConvertSettings g_settings;

// 取得設定檔完整路徑（<pluginsConfigDir>\ZhConvert.ini）。
std::wstring getSettingsIniPath();

// 從 ini 載入到 g_settings（檔案不存在則保留預設）。
void loadSettings();

// 將 g_settings 寫入 ini。
void saveSettings();
