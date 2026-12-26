// INI editing that leaves everything it does not change untouched, comments included.
// Sections and keys are not case sensitive, as in both modules.
#pragma once
#include <optional>
#include <string>
#include <vector>

std::string Trim(const std::string &text);
std::string Lower(std::string text);
std::vector<std::string> SplitLines(const std::string &text);

class Ini {
public:
    bool Load(const std::string &path); // A missing file loads as empty and returns false
    void Parse(const std::string &text);
    std::string Text() const;
    bool Save(const std::string &path) const;

    std::optional<std::string> Get(const std::string &section, const std::string &key) const;
    std::string Get(const std::string &section, const std::string &key, const std::string &fallback) const;
    void Set(const std::string &section, const std::string &key, const std::string &value);

    bool HasSection(const std::string &section) const;
    std::vector<std::string> Sections() const;                     // Lower case, in file order
    std::string SectionComment(const std::string &section) const;  // Text after "[section] ;"
    std::string SectionBody(const std::string &section) const;     // Lines after the header, up to the next one
    void SetSectionBody(const std::string &section, const std::string &body);

private:
    int FindSection(const std::string &section) const;
    int SectionEnd(int start) const;
    std::vector<std::string> m_lines;
};

// One-shot helpers
std::string GetIni(const std::string &path, const std::string &section, const std::string &key, const std::string &fallback);
bool SetIni(const std::string &path, const std::string &section, const std::string &key, const std::string &value);
