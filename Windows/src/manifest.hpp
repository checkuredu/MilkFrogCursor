#pragma once
#include "common.hpp"

struct Character {
    wstring name, credit, titles[PoseCount];
    int x[PoseCount]{}, y[PoseCount]{};
};
// Narrow parser for the character workshop schema. Only the eight known
// local filenames can be requested. JSON cannot supply paths or URLs.
struct Reader {
    wstring text;
    size_t pos = 0;
    bool take(wchar_t c) {
        while (pos < text.size() && wcschr(L" \t\r\n", text[pos])) pos++;
        if (pos >= text.size() || text[pos] != c) return false;
        pos++;
        return true;
    }
    bool word(wstring& out, size_t limit) {
        if (!take('"')) return false;
        out.clear();
        size_t count = 0;
        bool high = false, visible = false;
        while (pos < text.size()) {
            wchar_t c = text[pos++];
            if (c == '"') return !high && visible;
            if (c == '\\') {
                if (pos >= text.size()) return false;
                c = text[pos++];
                if (c == 'u') {
                    unsigned code = 0;
                    for (int i = 0; i < 4; i++) {
                        if (pos >= text.size()) return false;
                        wchar_t d = text[pos++];
                        if (!iswxdigit(d)) return false;
                        code = code * 16 + (d <= '9' ? d - '0' : (d | 32) - 'a' + 10);
                    }
                    c = (wchar_t)code;
                } else if (c != '\\' && c != '"' && c != '/')
                    return false;
            }
            if (c < 32 || (c >= 0x7f && c <= 0x9f) || (c >= 0x200b && c <= 0x200f) ||
                (c >= 0x2028 && c <= 0x202e) || (c >= 0x2060 && c <= 0x206f) || c == 0xfeff)
                return false;
            if ((c >= 0xdc00 && c <= 0xdfff) != high) return false;
            high = c >= 0xd800 && c <= 0xdbff;
            if (!high && ++count > limit) return false;
            if (!iswspace(c) && c != 0x3000) visible = true;
            out += c;
        }
        return false;
    }
    bool tip(int& x) {
        while (pos < text.size() && wcschr(L" \t\r\n", text[pos])) pos++;
        size_t start = pos;
        x = 0;
        while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
            x = x * 10 + text[pos++] - '0';
            if (x > 199) return false;
        }
        return pos > start && (pos == start + 1 || text[start] != '0');
    }
    template <typename F> bool object(int count, F member) {
        if (!take('{')) return false;
        unsigned seen = 0;
        for (int i = 0; i < count; i++) {
            wstring name;
            if ((i && !take(',')) || !word(name, 20) || !take(':')) return false;
            int key = member(name);
            if (key < 0 || key >= count || (seen & (1u << key))) return false;
            seen |= 1u << key;
        }
        return take('}');
    }
    bool parse(const BYTE* p, int n, Character& a) {
        if (!p || n < 1 || n > 65536) return false;
        text.resize(n);
        int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char*)p, n, text.data(), n);
        if (!len || wmemchr(text.data(), 0, len)) return false;
        text.resize(len);
        pos = text[0] == 0xfeff;
        bool ok = object(3, [&](const wstring& name) {
            if (name == L"name") return word(a.name, 24) ? 0 : -1;
            if (name == L"credit") return word(a.credit, 160) ? 1 : -1;
            if (name != L"roles") return -1;
            return object(PoseCount,
                          [&](const wstring& role) {
                              int r = 0;
                              while (r < PoseCount && role != keys[r]) r++;
                              if (r == PoseCount) return -1;
                              return object(2,
                                            [&](const wstring& key) {
                                                if (key == L"title") return word(a.titles[r], 20) ? 0 : -1;
                                                return key == L"tip" && take('[') && tip(a.x[r]) && take(',') &&
                                                               tip(a.y[r]) && take(']')
                                                           ? 1
                                                           : -1;
                                            })
                                         ? r
                                         : -1;
                          })
                       ? 2
                       : -1;
        });
        while (pos < text.size() && wcschr(L" \r\n\t", text[pos])) pos++;
        return ok && pos == text.size();
    }
};
