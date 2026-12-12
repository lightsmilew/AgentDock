#pragma once
#include "core.hpp"

namespace ad {
// Presentation copy only  Never apply this to editable values or persisted data
inline std::string ui_copy(const std::string &value) {
    auto source = wide(value);
    std::vector<WORD> types(source.size());
    if (!source.empty())
        GetStringTypeW(CT_CTYPE1, source.data(), (int)source.size(), types.data());
    std::wstring result;
    for (size_t i = 0; i < source.size(); ++i) {
        auto c = source[i];
        bool punctuation = (types[i] & C1_PUNCT) || (c >= 0x2000 && c <= 0x206f) ||
                           (c >= 0x2190 && c <= 0x22ff) || c == 0x00b7 || c == 0x2022;
        if (punctuation || c == L' ' || c == L'\t') {
            if (!result.empty() && result.back() != L' ' && result.back() != L'\n')
                result += L' ';
        } else
            result += c;
    }
    return trim(utf8(result));
}
inline std::string ui_bytes(uint64_t value) {
    const char *units[] = {"B", "KB", "MB", "GB", "TB"};
    double amount = (double)value;
    int unit = 0;
    while (amount >= 1024 && unit < 4) {
        amount /= 1024;
        ++unit;
    }
    return std::to_string((uint64_t)(amount + .5)) + " " + units[unit];
}
} // namespace ad
