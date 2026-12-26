// Just enough JSON to read a GitHub release.
#pragma once
#include <map>
#include <string>
#include <vector>

class Json {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    static bool Parse(const std::string &text, Json *out);

    Type GetType() const { return m_type; }
    const std::string &String() const { return m_text; }
    double Number() const { return m_number; }
    bool Bool() const { return m_number != 0; }
    const std::vector<Json> &Items() const { return m_items; }
    const Json &operator[](const std::string &key) const; // A null value when missing

private:
    struct Parser;
    Type m_type = Type::Null;
    std::string m_text;
    double m_number = 0;
    std::vector<Json> m_items;
    std::map<std::string, Json> m_members;
};
