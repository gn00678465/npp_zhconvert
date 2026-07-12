#include "ZhConvertCodec.h"
#include "nlohmann/json.hpp"

namespace zhc {

std::string urlEncode(const std::string& s) {
    static const char hex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(s.size() * 3);
    for (unsigned char c : s) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~') {
            out += static_cast<char>(c);
        } else {
            out += '%';
            out += hex[(c >> 4) & 0x0F];
            out += hex[c & 0x0F];
        }
    }
    return out;
}

std::string buildFormBody(const std::string& text, const std::string& converter, const ZhConvertOptions& opt) {
    std::string body;
    body += "converter=";
    body += urlEncode(converter);
    body += "&text=";
    body += urlEncode(text);
    body += "&cleanUpText=";
    body += (opt.cleanUpText ? "1" : "0");
    body += "&ensureNewlineAtEof=";
    body += (opt.ensureNewlineAtEof ? "1" : "0");
    body += "&trimTrailingWhiteSpaces=";
    body += (opt.trimTrailingWhiteSpaces ? "1" : "0");
    if (!opt.modules.empty()) {
        body += "&modules=";
        body += urlEncode(opt.modules);
    }
    return body;
}

ZhConvertResult parseResponse(const std::string& jsonBody) {
    ZhConvertResult result;
    try {
        nlohmann::json j = nlohmann::json::parse(jsonBody);
        int code = j.value("code", -1);
        if (code == 0) {
            result.ok = true;
            result.text = j.at("data").value("text", std::string());
            result.kind = ZhConvertErrorKind::None;
        } else {
            result.ok = false;
            std::string msg = j.value("msg", std::string());
            if (msg.empty()) {
                msg = "zhconvert API returned error code " + std::to_string(code);
            }
            result.error = msg;
            result.kind = ZhConvertErrorKind::ApiError;
        }
    } catch (const std::exception& e) {
        result.ok = false;
        result.error = std::string("Failed to parse zhconvert API response: ") + e.what();
        result.kind = ZhConvertErrorKind::Parse;
    }
    return result;
}

} // namespace zhc
