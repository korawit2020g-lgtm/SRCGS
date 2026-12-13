#pragma once
#include "ThaiText.h"

namespace gsfeature {
inline bool NoticeStartsWith(const std::string& text, const char* prefix) {
    return text.find(prefix) == 0;
}
inline bool ImportantNotice(const std::string& text) {
    if (NoticeStartsWith(text, "[Boss]") || NoticeStartsWith(text, "[RandomBox]")) return true;
    bool event = NoticeStartsWith(text, "[CDM]") || NoticeStartsWith(text, "[Tyranny - Guild Kill]") ||
        NoticeStartsWith(text, "[Club War - ") || NoticeStartsWith(text, "[Country Battle - ");
    // Match the delimiter too: rank 10 must not be mistaken for rank 1.
    return event && text.find(Thai(L"\u0e2d\u0e31\u0e19\u0e14\u0e31\u0e1a 1 |")) != std::string::npos;
}
}
