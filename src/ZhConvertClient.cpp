#include "ZhConvertClient.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>

#include <algorithm>

namespace {

// RAII wrapper so every early-return path still closes the handle.
class WinHttpHandle {
public:
    WinHttpHandle() = default;
    explicit WinHttpHandle(HINTERNET h) : h_(h) {}
    ~WinHttpHandle() { if (h_) WinHttpCloseHandle(h_); }
    WinHttpHandle(const WinHttpHandle&) = delete;
    WinHttpHandle& operator=(const WinHttpHandle&) = delete;

    HINTERNET get() const { return h_; }
    HINTERNET* addressOf() { return &h_; }
    explicit operator bool() const { return h_ != nullptr; }
    void reset(HINTERNET h) {
        if (h_) WinHttpCloseHandle(h_);
        h_ = h;
    }

private:
    HINTERNET h_ = nullptr;
};

ZhConvertResult makeStepError(const char* step) {
    ZhConvertResult r;
    r.ok = false;
    r.error = std::string("WinHTTP step '") + step + "' failed, GetLastError=" + std::to_string(GetLastError());
    r.kind = ZhConvertErrorKind::Network;
    return r;
}

} // namespace

namespace zhc {

ZhConvertResult convert(const std::string& text, const std::string& converter, const ZhConvertOptions& opt) {
    const std::string body = zhc::buildFormBody(text, converter, opt);

    WinHttpHandle hSession(WinHttpOpen(
        L"NppZhConvert/1.0",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0));
    if (!hSession) {
        return makeStepError("WinHttpOpen");
    }

    // Split the overall timeout budget: resolve/connect get a smaller slice,
    // send/receive get the full budget so large payloads have room.
    const int resolveConnectTimeout = std::min(opt.timeoutMs, 5000);
    if (!WinHttpSetTimeouts(hSession.get(), resolveConnectTimeout, resolveConnectTimeout, opt.timeoutMs, opt.timeoutMs)) {
        return makeStepError("WinHttpSetTimeouts");
    }

    WinHttpHandle hConnect(WinHttpConnect(
        hSession.get(),
        L"api.zhconvert.org",
        INTERNET_DEFAULT_HTTPS_PORT,
        0));
    if (!hConnect) {
        return makeStepError("WinHttpConnect");
    }

    // Only the "build request -> send -> receive -> read body -> check status"
    // portion is retried; the session/connect handles above are created once
    // and reused across attempts. Total attempts = 1 + opt.maxRetries.
    const int totalAttempts = 1 + std::max(0, opt.maxRetries);
    ZhConvertResult result;

    for (int attempt = 0; attempt < totalAttempts; ++attempt) {
        if (attempt > 0) {
            Sleep(static_cast<DWORD>(400 * attempt)); // linear backoff before each retry
        }

        WinHttpHandle hRequest(WinHttpOpenRequest(
            hConnect.get(),
            L"POST",
            L"/convert",
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE));
        if (!hRequest) {
            result = makeStepError("WinHttpOpenRequest");
            continue;
        }

        static const wchar_t kContentTypeHeader[] = L"Content-Type: application/x-www-form-urlencoded";
        if (!WinHttpAddRequestHeaders(
                hRequest.get(),
                kContentTypeHeader,
                static_cast<DWORD>(-1),
                WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE)) {
            result = makeStepError("WinHttpAddRequestHeaders");
            continue;
        }

        if (!WinHttpSendRequest(
                hRequest.get(),
                WINHTTP_NO_ADDITIONAL_HEADERS,
                0,
                const_cast<char*>(body.data()),
                static_cast<DWORD>(body.size()),
                static_cast<DWORD>(body.size()),
                0)) {
            result = makeStepError("WinHttpSendRequest");
            continue;
        }

        if (!WinHttpReceiveResponse(hRequest.get(), nullptr)) {
            result = makeStepError("WinHttpReceiveResponse");
            continue;
        }

        DWORD statusCode = 0;
        DWORD statusCodeSize = sizeof(statusCode);
        if (!WinHttpQueryHeaders(
                hRequest.get(),
                WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX,
                &statusCode,
                &statusCodeSize,
                WINHTTP_NO_HEADER_INDEX)) {
            result = makeStepError("WinHttpQueryHeaders");
            continue;
        }

        std::string responseBody;
        bool readStepFailed = false;
        for (;;) {
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(hRequest.get(), &available)) {
                result = makeStepError("WinHttpQueryDataAvailable");
                readStepFailed = true;
                break;
            }
            if (available == 0) {
                break;
            }

            std::string chunk(available, '\0');
            DWORD bytesRead = 0;
            if (!WinHttpReadData(hRequest.get(), &chunk[0], available, &bytesRead)) {
                result = makeStepError("WinHttpReadData");
                readStepFailed = true;
                break;
            }
            chunk.resize(bytesRead);
            responseBody += chunk;
        }
        if (readStepFailed) {
            continue;
        }

        if (statusCode >= 200 && statusCode < 300) {
            // Success: let the codec decide kind (None / ApiError / Parse).
            result = zhc::parseResponse(responseBody);
            return result;
        }

        if (statusCode >= 500 && statusCode < 600) {
            // Upstream server hiccup: eligible for retry.
            ZhConvertResult parsed = zhc::parseResponse(responseBody);
            result.ok = false;
            result.kind = ZhConvertErrorKind::HttpServer;
            result.error = "繁化姬伺服器暫時異常 (HTTP " + std::to_string(statusCode) + ")，請稍後再試";
            if (!parsed.error.empty()) {
                result.error += ": " + parsed.error;
            }
            continue;
        }

        // Other non-2xx (mainly 4xx): client-side problem, no retry.
        ZhConvertResult parsed = zhc::parseResponse(responseBody);
        result.ok = false;
        result.kind = ZhConvertErrorKind::HttpClient;
        result.error = "HTTP " + std::to_string(statusCode);
        if (!parsed.error.empty()) {
            result.error += ": " + parsed.error;
        }
        return result;
    }

    // Retries exhausted; return the last recorded failure.
    return result;
}

} // namespace zhc
