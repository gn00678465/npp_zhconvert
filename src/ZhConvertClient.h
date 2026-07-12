#pragma once
#include "ZhConvertCodec.h"
#include <string>
namespace zhc {
    // 同步呼叫繁化姬 API（WinHTTP，HTTPS）。text 為 UTF-8。
    ZhConvertResult convert(const std::string& text, const std::string& converter, const ZhConvertOptions& opt);
}
