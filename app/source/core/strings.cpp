#include "strings.hpp"

#include <cstdarg>
#include <cstdio>

#include "ini.hpp"
#include "paths.hpp"

namespace {
Language g_language = Language::English;

constexpr const char *Table[][2] = {
#define X(id, en, it) {en, it},
    TEXTS(X)
#undef X
};
} // namespace

void UseLanguage(Language language) { g_language = language; }
Language GetLanguage() { return g_language; }

void LoadLanguage() { g_language = GetIni(paths::Settings, "general", "language", "en") == "it" ? Language::Italian : Language::English; }

bool SaveLanguage(Language language) {
    g_language = language;
    return SetIni(paths::Settings, "general", "language", language == Language::Italian ? "it" : "en");
}

const char *TrIn(Text text, Language language) { return Table[static_cast<int>(text)][static_cast<int>(language)]; }
const char *Tr(Text text) { return TrIn(text, g_language); }

std::string Trf(Text text, ...) {
    char buffer[512];
    va_list args;
    va_start(args, text);
    vsnprintf(buffer, sizeof(buffer), Tr(text), args);
    va_end(args);
    return buffer;
}
