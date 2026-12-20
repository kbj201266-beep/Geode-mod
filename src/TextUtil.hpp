#pragma once

#include <string>

namespace aimd {

inline std::string trimText(std::string const& in) {
    auto isSpace = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; };
    size_t start = 0;
    size_t end = in.size();
    while (start < end && isSpace(in[start])) ++start;
    while (end > start && isSpace(in[end - 1])) --end;
    return in.substr(start, end - start);
}

// Drops invalid UTF-8 bytes and control characters so the text is safe to show and to send as JSON.
inline std::string sanitizeUtf8(std::string const& in) {
    std::string out;
    out.reserve(in.size());
    size_t i = 0;
    while (i < in.size()) {
        auto c = static_cast<unsigned char>(in[i]);
        size_t len = 0;
        if (c < 0x80) len = 1;
        else if ((c >> 5) == 0x6) len = 2;
        else if ((c >> 4) == 0xE) len = 3;
        else if ((c >> 3) == 0x1E) len = 4;
        if (len == 0 || i + len > in.size()) {
            ++i;
            continue;
        }
        bool valid = true;
        for (size_t k = 1; k < len; ++k) {
            if ((static_cast<unsigned char>(in[i + k]) & 0xC0) != 0x80) {
                valid = false;
                break;
            }
        }
        if (!valid) {
            ++i;
            continue;
        }
        if (len == 1 && c < 0x20) {
            out.push_back(c == '\n' ? '\n' : ' ');
        }
        else {
            out.append(in, i, len);
        }
        i += len;
    }
    return out;
}

// Cuts text to at most maxBytes without splitting a UTF-8 character.
inline std::string truncateUtf8(std::string const& in, size_t maxBytes) {
    if (in.size() <= maxBytes) return in;
    size_t cut = maxBytes;
    while (cut > 0 && (static_cast<unsigned char>(in[cut]) & 0xC0) == 0x80) --cut;
    return in.substr(0, cut) + "...";
}

} // namespace aimd
