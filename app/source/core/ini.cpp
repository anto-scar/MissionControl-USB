#include "ini.hpp"

#include <algorithm>
#include <cctype>

#include "files.hpp"

std::string Trim(const std::string &text) {
    const size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return "";
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

std::string Lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

std::vector<std::string> SplitLines(const std::string &text) {
    std::vector<std::string> lines;
    size_t start = 0;
    while (start < text.size()) {
        size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        lines.push_back(line);
        start = end + 1;
    }
    return lines;
}

namespace {

bool IsHeader(const std::string &line, std::string *name) {
    const size_t first = line.find_first_not_of(" \t");
    if (first == std::string::npos || line[first] != '[')
        return false;
    const std::string trimmed = Trim(line);
    const size_t end = trimmed.find(']');
    if (end == std::string::npos)
        return false;
    *name = Lower(Trim(trimmed.substr(1, end - 1)));
    return true;
}

bool IsKey(const std::string &line, const std::string &key, std::string *value) {
    const std::string trimmed = Trim(line);
    if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#')
        return false;
    const size_t equals = trimmed.find('=');
    if (equals == std::string::npos || Lower(Trim(trimmed.substr(0, equals))) != Lower(key))
        return false;
    std::string text = trimmed.substr(equals + 1);
    // A comment on the same line starts at a ';' that follows a space
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == ';' && (i == 0 || text[i - 1] == ' ' || text[i - 1] == '\t')) {
            text.resize(i);
            break;
        }
    }
    *value = Trim(text);
    return true;
}

} // namespace

bool Ini::Load(const std::string &path) {
    std::string text;
    const bool ok = files::Read(path, &text);
    Parse(text);
    return ok;
}

void Ini::Parse(const std::string &text) { m_lines = SplitLines(text); }

std::string Ini::Text() const {
    std::string text;
    for (const std::string &line : m_lines)
        text += line + "\n";
    return text;
}

bool Ini::Save(const std::string &path) const { return files::MakeDirectories(files::Parent(path)) && files::Write(path, Text()); }

int Ini::FindSection(const std::string &section) const {
    std::string name;
    for (size_t i = 0; i < m_lines.size(); i++)
        if (IsHeader(m_lines[i], &name) && name == Lower(section))
            return static_cast<int>(i);
    return -1;
}

int Ini::SectionEnd(int start) const {
    std::string name;
    int i = start + 1;
    while (i < static_cast<int>(m_lines.size()) && !IsHeader(m_lines[i], &name))
        i++;
    return i;
}

std::optional<std::string> Ini::Get(const std::string &section, const std::string &key) const {
    // Both modules keep the last value when a key is repeated
    std::optional<std::string> result;
    std::string current, name, value;
    for (const std::string &line : m_lines) {
        if (IsHeader(line, &name))
            current = name;
        else if (current == Lower(section) && IsKey(line, key, &value))
            result = value;
    }
    return result;
}

std::string Ini::Get(const std::string &section, const std::string &key, const std::string &fallback) const {
    return Get(section, key).value_or(fallback);
}

void Ini::Set(const std::string &section, const std::string &key, const std::string &value) {
    const std::string entry = key + "=" + value;
    std::string current, name, old;
    bool replaced = false;
    for (std::string &line : m_lines) {
        if (IsHeader(line, &name)) {
            current = name;
        } else if (current == Lower(section) && IsKey(line, key, &old)) {
            line = entry;
            replaced = true;
        }
    }
    if (replaced)
        return;
    int header = FindSection(section);
    if (header < 0) {
        if (!m_lines.empty() && !Trim(m_lines.back()).empty())
            m_lines.push_back("");
        m_lines.push_back("[" + section + "]");
        header = static_cast<int>(m_lines.size()) - 1;
    }
    m_lines.insert(m_lines.begin() + header + 1, entry);
}

bool Ini::HasSection(const std::string &section) const { return FindSection(section) >= 0; }

std::vector<std::string> Ini::Sections() const {
    std::vector<std::string> names;
    std::string name;
    for (const std::string &line : m_lines)
        if (IsHeader(line, &name) && std::find(names.begin(), names.end(), name) == names.end())
            names.push_back(name);
    return names;
}

std::string Ini::SectionComment(const std::string &section) const {
    const int header = FindSection(section);
    if (header < 0)
        return "";
    const size_t comment = m_lines[header].find(';', m_lines[header].find(']'));
    return comment == std::string::npos ? "" : Trim(m_lines[header].substr(comment + 1));
}

std::string Ini::SectionBody(const std::string &section) const {
    const int header = FindSection(section);
    std::string body;
    if (header >= 0)
        for (int i = header + 1; i < SectionEnd(header); i++)
            body += m_lines[i] + "\n";
    return body;
}

void Ini::SetSectionBody(const std::string &section, const std::string &body) {
    int header = FindSection(section);
    if (header < 0) {
        m_lines.push_back("[" + section + "]");
        header = static_cast<int>(m_lines.size()) - 1;
    }
    const std::vector<std::string> lines = SplitLines(body);
    m_lines.erase(m_lines.begin() + header + 1, m_lines.begin() + SectionEnd(header));
    m_lines.insert(m_lines.begin() + header + 1, lines.begin(), lines.end());
}

std::string GetIni(const std::string &path, const std::string &section, const std::string &key, const std::string &fallback) {
    Ini ini;
    ini.Load(path);
    return ini.Get(section, key, fallback);
}

bool SetIni(const std::string &path, const std::string &section, const std::string &key, const std::string &value) {
    Ini ini;
    if (!ini.Load(path) && files::Exists(path))
        return false; // Unreadable: never replace it with an almost empty file
    ini.Set(section, key, value);
    return ini.Save(path);
}
