#pragma once
#include <string>

struct ZhConvertOptions {
    bool cleanUpText = false;
    bool ensureNewlineAtEof = false;
    bool trimTrailingWhiteSpaces = false;
    std::string modules;   // JSON 字串，空字串代表不送
    int  timeoutMs = 15000;
    int  maxRetries = 3;   // 對 5xx 的最多重試次數（總嘗試 = 1 + 重試上限內的次數，見下）
};

enum class ZhConvertErrorKind {
    None,        // 成功
    Network,     // WinHTTP/連線層失敗（DNS、逾時、TLS 等）
    HttpServer,  // HTTP 5xx（上游伺服器暫時異常，含重試後仍失敗）
    HttpClient,  // HTTP 4xx（用戶端請求問題）
    ApiError,    // HTTP 2xx 但 JSON code != 0
    Parse        // 回應無法解析為預期 JSON
};

struct ZhConvertResult {
    bool ok = false;
    std::string text;   // ok 時為轉換後 UTF-8 文字
    std::string error;  // !ok 時為可讀錯誤訊息
    ZhConvertErrorKind kind = ZhConvertErrorKind::None;
};

namespace zhc {
    // 對 application/x-www-form-urlencoded 做 percent-encode（逐 byte，unreserved 以外一律 %XX，空白編為 %20 不是 +）
    std::string urlEncode(const std::string& s);
    // 組出 request body：converter=..&text=..（含選填參數）
    std::string buildFormBody(const std::string& text, const std::string& converter, const ZhConvertOptions& opt);
    // 解析 API 回應 JSON body -> ZhConvertResult（try/catch parse_error）
    ZhConvertResult parseResponse(const std::string& jsonBody);
}
