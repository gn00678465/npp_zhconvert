# ZhConvert

ZhConvert 是一個 [Notepad++](https://notepad-plus-plus.org/) 外掛，透過[繁化姬](https://zhconvert.org/)（zhconvert.org）API 提供中文繁簡轉換功能。

## 功能

外掛選單提供以下轉換項目：

- 繁體化
- 簡體化
- 台灣化
- 中國化
- 香港化

行為說明：

- 若編輯區有選取文字，僅轉換選取範圍；否則轉換整份文件。
- 轉換結果會就地取代原文字，並可透過 Notepad++ 的 Undo 復原。
- 選單「設定...」可開啟設定對話框，調整：
  - 清理文本（cleanUpText）
  - 確保檔尾換行（ensureNewlineAtEof）
  - 移除行尾空白（trimTrailingWhiteSpaces）
  - 逾時時間
  - 重試次數

  設定會存於外掛設定目錄下的 `ZhConvert.ini`。

## 快速開始

1. **建置**：用 Visual Studio / MSBuild 編出對應架構的 `ZhConvert.dll`（見下方「建置」）。
2. **找到對應架構的 DLL**：依 Notepad++ 的架構（64-bit / 32-bit / ARM64）選用 `bin64`、`bin` 或 `arm64` 資料夾內的 `ZhConvert.dll`。
3. **放進正確資料夾**：在 Notepad++ 安裝目錄的 `plugins\` 下建立 `ZhConvert` 資料夾，把 DLL 放進去，得到 `plugins\ZhConvert\ZhConvert.dll`。
4. **重新啟動 Notepad++**：外掛選單應會出現 `ZhConvert`。

詳細步驟與常見錯誤請見下方「安裝」章節。

## 建置

使用 Visual Studio 2022（支援 v143 / v145 平台工具組）開啟 `vs.proj\NppPluginTemplate.vcxproj` 建置，或以 MSBuild 指令建置：

```
msbuild vs.proj\NppPluginTemplate.vcxproj /p:configuration=Release /p:platform=x64
msbuild vs.proj\NppPluginTemplate.vcxproj /p:configuration=Release /p:platform=Win32
msbuild vs.proj\NppPluginTemplate.vcxproj /p:configuration=Release /p:platform=ARM64
```

產出位置：

- x64：`bin64\ZhConvert.dll`
- Win32：`bin\ZhConvert.dll`
- ARM64：`arm64\ZhConvert.dll`

相依項目：

- Windows 原生 WinHTTP（系統內建，無需另行安裝）
- 單一 header 的 [nlohmann/json](https://github.com/nlohmann/json)，已隨附於 `src\third_party\`

## 安裝

現代 Notepad++（7.6.3 以後）只會從 `plugins\<外掛名>\<外掛名>.dll` 這種「同名子資料夾」結構載入外掛，**請手動安裝，不要用「匯入外掛」功能**。

### 步驟

1. 找到 Notepad++ 安裝目錄，例如 `C:\Program Files\Notepad++\`。
2. 在其中的 `plugins\` 資料夾內，新建一個名為 `ZhConvert` 的資料夾。
3. 把對應架構的 `ZhConvert.dll`（見下方「架構需相符」）複製進去，最終路徑必須是：

   ```
   C:\Program Files\Notepad++\plugins\ZhConvert\ZhConvert.dll
   ```

   **資料夾名稱與 DLL 檔名都必須是 `ZhConvert`**，否則 Notepad++ 不會載入。
4. **重新啟動 Notepad++**（若正在執行中，須完全關閉再開啟）。

> 若 Notepad++ 安裝於 `C:\Program Files\`（或其他受保護的系統目錄），複製檔案需要系統管理員權限，可能會跳出 UAC 提示，請允許。

### 不要使用「匯入外掛」

請**不要**使用「設定 → 匯入 → 匯入外掛 (Settings → Import → Import Plugin(s))」來安裝本外掛。這是舊版相容機制，在現代 Notepad++ 上常常沒有把 DLL 放到 `plugins\ZhConvert\ZhConvert.dll` 這個正確位置，導致外掛選單不會出現。請一律採用上方「步驟」手動複製 DLL。

### 架構需相符

Notepad++ 的位元架構必須與 DLL 相符，否則外掛會**靜默無法載入**（不會有錯誤訊息，選單就是不出現）：

| Notepad++ 架構 | 對應 DLL |
| --- | --- |
| 64-bit | `bin64\ZhConvert.dll` |
| 32-bit | `bin\ZhConvert.dll` |
| ARM64 | `arm64\ZhConvert.dll` |

查詢 Notepad++ 的架構：選單 **?（說明）→ Debug Info（偵錯資訊）**，其中會顯示目前是 64-bit、32-bit 或 ARM64。

### 驗證安裝成功

重新啟動 Notepad++ 後，檢查頂層選單的**外掛程式**中是否出現 **ZhConvert** 子選單，內含：繁體化、簡體化、台灣化、中國化、香港化、設定...、關於。若沒有出現，請依序檢查：資料夾/檔名是否為 `ZhConvert`、DLL 架構是否與 Notepad++ 相符、是否已完全重啟 Notepad++。

## 已知限制與注意事項

- 需要網路連線才能使用轉換功能；轉換為同步呼叫，若文件較大或網路較慢，UI 會短暫等待（顯示沙漏游標）。
- 繁化姬正式 API 目前對部分中文輸入會**間歇性**回傳 HTTP 500（其伺服器端字幕格式偵測的已知 bug，與本外掛的請求內容無關）。外掛已針對 5xx 錯誤做有限次數的自動重試，若仍失敗會提示「繁化姬伺服器暫時異常，請稍後再試」。
- 外掛假設 Notepad++ 編輯區內容為 UTF-8（Notepad++ 內部緩衝區本身即為 UTF-8）。
- 單次轉換文字長度上限約 2MB（受繁化姬 API 的 `maxPostBodyBytes` 限制）。

## 授權

本專案衍生自 Don HO 的 Notepad++ plugin 範本，採用 GPL 授權，詳見 [license.txt](license.txt)。
