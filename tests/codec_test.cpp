// Offline unit tests for ZhConvertCodec.
// No network, no WinHTTP — pure codec logic only.

#include "../src/ZhConvertCodec.h"

#include <cstdio>
#include <string>

namespace {

int g_passCount = 0;
int g_failCount = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        std::printf("PASS: %s\n", name.c_str());
        ++g_passCount;
    } else {
        std::printf("FAIL: %s\n", name.c_str());
        ++g_failCount;
    }
}

void testUrlEncode() {
    // "記" = E8 A8 98, "憶" = E6 86 B6, "體" = E9 AB 94 (UTF-8 bytes)
    const std::string chinese = "\xE8\xA8\x98\xE6\x86\xB6\xE9\xAB\x94";
    const std::string encoded = zhc::urlEncode(chinese);
    check(encoded == "%E8%A8%98%E6%86%B6%E9%AB%94",
          "urlEncode: Chinese UTF-8 bytes -> %XX");

    check(zhc::urlEncode("a b~c") == "a%20b~c",
          "urlEncode: space -> %20, unreserved untouched");

    check(zhc::urlEncode("AZaz09-_.~") == "AZaz09-_.~",
          "urlEncode: unreserved characters not encoded");
}

void testParseResponseSuccess() {
    const std::string body = "{\"code\":0,\"data\":{\"text\":\"\xE8\xA8\x98\xE6\x86\xB6\xE9\xAB\x94\"},\"msg\":\"\"}";
    ZhConvertResult r = zhc::parseResponse(body);
    check(r.ok, "parseResponse: success sample -> ok=true");
    check(r.text == "\xE8\xA8\x98\xE6\x86\xB6\xE9\xAB\x94",
          "parseResponse: success sample -> text matches data.text");
    check(r.kind == ZhConvertErrorKind::None,
          "parseResponse: success sample -> kind=None");
}

void testParseResponseFailure() {
    const std::string body = "{\"code\":1,\"data\":null,\"msg\":\"some error\"}";
    ZhConvertResult r = zhc::parseResponse(body);
    check(!r.ok, "parseResponse: failure sample -> ok=false");
    check(r.error.find("some error") != std::string::npos,
          "parseResponse: failure sample -> error contains msg");
    check(r.kind == ZhConvertErrorKind::ApiError,
          "parseResponse: failure sample (code!=0) -> kind=ApiError");
}

void testParseResponseInvalidJson() {
    ZhConvertResult r = zhc::parseResponse("not json");
    check(!r.ok, "parseResponse: invalid JSON -> ok=false (no crash)");
    check(r.kind == ZhConvertErrorKind::Parse,
          "parseResponse: invalid JSON -> kind=Parse");
}

void testBuildFormBody() {
    ZhConvertOptions opt;
    const std::string body = zhc::buildFormBody("hello", "Taiwan", opt);
    check(body.find("converter=Taiwan") != std::string::npos,
          "buildFormBody: contains converter=Taiwan");
    check(body.find("text=hello") != std::string::npos,
          "buildFormBody: contains text=hello");
    check(body.rfind("converter=", 0) == 0,
          "buildFormBody: starts with converter=");
}

} // namespace

int main() {
    testUrlEncode();
    testParseResponseSuccess();
    testParseResponseFailure();
    testParseResponseInvalidJson();
    testBuildFormBody();

    std::printf("\n%d passed, %d failed\n", g_passCount, g_failCount);
    return g_failCount == 0 ? 0 : 1;
}
