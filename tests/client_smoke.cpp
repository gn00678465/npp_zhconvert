// Live smoke test for ZhConvertClient. Actually hits the 繁化姬 API over HTTPS.
// Not part of the plugin build; build/run standalone (see task instructions).
// Because the API is known to intermittently return HTTP 500, this test is NOT
// a hard pass/fail gate -- it just prints what happened so a human can eyeball it.

#include "../src/ZhConvertClient.h"

#include <cstdio>
#include <string>

namespace {

const char* kindToString(ZhConvertErrorKind kind) {
    switch (kind) {
        case ZhConvertErrorKind::None:       return "None";
        case ZhConvertErrorKind::Network:    return "Network";
        case ZhConvertErrorKind::HttpServer: return "HttpServer";
        case ZhConvertErrorKind::HttpClient: return "HttpClient";
        case ZhConvertErrorKind::ApiError:   return "ApiError";
        case ZhConvertErrorKind::Parse:      return "Parse";
    }
    return "Unknown";
}

} // namespace

int main() {
    ZhConvertOptions opt;

    ZhConvertResult r = zhc::convert("软件测试你好", "Taiwan", opt);

    std::printf("ok    = %s\n", r.ok ? "true" : "false");
    std::printf("kind  = %s\n", kindToString(r.kind));
    std::printf("error = %s\n", r.error.c_str());
    if (r.ok) {
        std::printf("text  = %s\n", r.text.c_str());
    }

    return 0;
}
