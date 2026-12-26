#include "json.hpp"

#include <cstdlib>
#include <cstring>

struct Json::Parser {
    const char *cursor;
    const char *end;

    void Skip() {
        while (cursor < end && (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r'))
            cursor++;
    }
    bool Take(char c) {
        Skip();
        if (cursor >= end || *cursor != c)
            return false;
        cursor++;
        return true;
    }
    bool Word(const char *word) {
        const size_t size = std::strlen(word);
        if (static_cast<size_t>(end - cursor) < size || std::strncmp(cursor, word, size) != 0)
            return false;
        cursor += size;
        return true;
    }
    static void AppendUtf8(std::string *out, unsigned cp) {
        if (cp < 0x80) {
            *out += static_cast<char>(cp);
        } else if (cp < 0x800) {
            *out += static_cast<char>(0xC0 | cp >> 6);
            *out += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            *out += static_cast<char>(0xE0 | cp >> 12);
            *out += static_cast<char>(0x80 | (cp >> 6 & 0x3F));
            *out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            *out += static_cast<char>(0xF0 | cp >> 18);
            *out += static_cast<char>(0x80 | (cp >> 12 & 0x3F));
            *out += static_cast<char>(0x80 | (cp >> 6 & 0x3F));
            *out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }
    bool Hex(unsigned *out) {
        if (end - cursor < 4)
            return false;
        const std::string digits(cursor, 4);
        char *stop = nullptr;
        *out = static_cast<unsigned>(std::strtoul(digits.c_str(), &stop, 16));
        cursor += 4;
        return stop == digits.c_str() + 4;
    }
    bool Text(std::string *out) {
        if (!Take('"'))
            return false;
        while (cursor < end && *cursor != '"') {
            if (*cursor != '\\') {
                *out += *cursor++;
                continue;
            }
            if (++cursor >= end)
                return false;
            const char escape = *cursor++;
            switch (escape) {
                case 'n': *out += '\n'; break;
                case 't': *out += '\t'; break;
                case 'r': *out += '\r'; break;
                case 'b': case 'f': break;
                case 'u': {
                    unsigned cp = 0, low = 0;
                    if (!Hex(&cp))
                        return false;
                    if (cp >= 0xD800 && cp < 0xDC00) {
                        if (!Word("\\u") || !Hex(&low) || low < 0xDC00 || low > 0xDFFF)
                            return false;
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                    }
                    AppendUtf8(out, cp);
                    break;
                }
                default: *out += escape; break;
            }
        }
        return Take('"');
    }
    bool Value(Json *out, int depth) {
        Skip();
        if (cursor >= end || depth > 32)
            return false;
        if (*cursor == '"') {
            out->m_type = Type::String;
            return Text(&out->m_text);
        }
        if (Take('{')) {
            out->m_type = Type::Object;
            if (Take('}'))
                return true;
            do {
                std::string key;
                Skip();
                if (!Text(&key) || !Take(':') || !Value(&out->m_members[key], depth + 1))
                    return false;
            } while (Take(','));
            return Take('}');
        }
        if (Take('[')) {
            out->m_type = Type::Array;
            if (Take(']'))
                return true;
            do {
                out->m_items.emplace_back();
                if (!Value(&out->m_items.back(), depth + 1))
                    return false;
            } while (Take(','));
            return Take(']');
        }
        if (Word("null"))
            return true;
        if (Word("true") || Word("false")) {
            out->m_type = Type::Bool;
            out->m_number = cursor[-2] == 'u';
            return true;
        }
        std::string number;
        while (cursor < end && std::strchr("+-.0123456789eE", *cursor) && *cursor != '\0')
            number += *cursor++;
        char *stop = nullptr;
        out->m_type = Type::Number;
        out->m_number = std::strtod(number.c_str(), &stop);
        return !number.empty() && *stop == '\0';
    }
};

bool Json::Parse(const std::string &text, Json *out) {
    *out = Json{};
    Parser parser{text.data(), text.data() + text.size()};
    if (!parser.Value(out, 0))
        return false;
    parser.Skip();
    return parser.cursor == parser.end;
}

const Json &Json::operator[](const std::string &key) const {
    static const Json Missing;
    const auto found = m_members.find(key);
    return found == m_members.end() ? Missing : found->second;
}
