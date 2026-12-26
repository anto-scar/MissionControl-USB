// Minimal reader for the release packages: stored and deflated entries, no encryption, no ZIP64.
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

class ZipReader {
public:
    struct Entry {
        std::string name;
        uint16_t method = 0;
        uint32_t crc = 0, packedSize = 0, size = 0, headerOffset = 0;
        bool IsDirectory() const { return !name.empty() && name.back() == '/'; }
    };

    ~ZipReader();
    bool Open(const std::string &path);
    const std::vector<Entry> &Entries() const { return m_entries; }
    bool Extract(const Entry &entry, const std::string &destination); // Checks size and CRC

private:
    FILE *m_file = nullptr;
    std::vector<Entry> m_entries;
};
