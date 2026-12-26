#include "zip.hpp"

#include <zlib.h>
#include <algorithm>
#include <cstring>

#include "files.hpp"

namespace {
constexpr uint32_t MaxEntrySize = 64 * 1024 * 1024;

uint16_t Read16(const uint8_t *data) { return static_cast<uint16_t>(data[0] | data[1] << 8); }
uint32_t Read32(const uint8_t *data) { return data[0] | data[1] << 8 | data[2] << 16 | uint32_t(data[3]) << 24; }
} // namespace

ZipReader::~ZipReader() {
    if (m_file)
        fclose(m_file);
}

bool ZipReader::Open(const std::string &path) {
    m_file = fopen(files::Real(path).c_str(), "rb");
    if (!m_file || fseek(m_file, 0, SEEK_END) != 0)
        return false;
    const long fileSize = ftell(m_file);

    // The end record is 22 bytes, plus a comment of up to 64 KB
    const long tailSize = std::min(fileSize, 22L + 0xFFFF);
    if (tailSize < 22)
        return false;
    std::vector<uint8_t> tail(tailSize);
    if (fseek(m_file, fileSize - tailSize, SEEK_SET) != 0 || fread(tail.data(), 1, tail.size(), m_file) != tail.size())
        return false;
    long end = tailSize - 22;
    while (end >= 0 && Read32(&tail[end]) != 0x06054b50)
        end--;
    if (end < 0)
        return false;

    const uint16_t count = Read16(&tail[end + 10]);
    const uint32_t directorySize = Read32(&tail[end + 12]);
    const uint32_t directoryOffset = Read32(&tail[end + 16]);
    if (uint64_t(directoryOffset) + directorySize > uint64_t(fileSize))
        return false;
    std::vector<uint8_t> directory(directorySize);
    if (fseek(m_file, directoryOffset, SEEK_SET) != 0 || fread(directory.data(), 1, directory.size(), m_file) != directory.size())
        return false;

    size_t at = 0;
    for (uint16_t i = 0; i < count; i++) {
        if (at + 46 > directory.size() || Read32(&directory[at]) != 0x02014b50)
            return false;
        const uint8_t *header = &directory[at];
        const size_t nameSize = Read16(header + 28);
        const size_t next = at + 46 + nameSize + Read16(header + 30) + Read16(header + 32);
        if (next > directory.size())
            return false;
        Entry entry;
        entry.name.assign(reinterpret_cast<const char *>(header + 46), nameSize);
        entry.method = Read16(header + 10);
        entry.crc = Read32(header + 16);
        entry.packedSize = Read32(header + 20);
        entry.size = Read32(header + 24);
        entry.headerOffset = Read32(header + 42);
        const bool encrypted = Read16(header + 8) & 1;
        if (encrypted || (entry.method != 0 && entry.method != 8) || entry.size > MaxEntrySize)
            return false;
        m_entries.push_back(entry);
        at = next;
    }
    return !m_entries.empty();
}

bool ZipReader::Extract(const Entry &entry, const std::string &destination) {
    uint8_t header[30];
    if (fseek(m_file, entry.headerOffset, SEEK_SET) != 0 || fread(header, 1, sizeof(header), m_file) != sizeof(header) ||
        Read32(header) != 0x04034b50 || fseek(m_file, Read16(header + 26) + Read16(header + 28), SEEK_CUR) != 0)
        return false;

    if (!files::MakeDirectories(files::Parent(destination)))
        return false;
    FILE *out = fopen(files::Real(destination).c_str(), "wb");
    if (!out)
        return false;

    z_stream stream = {};
    bool ok = entry.method == 0 || inflateInit2(&stream, -MAX_WBITS) == Z_OK;
    const bool inflating = ok && entry.method != 0;
    std::vector<uint8_t> input(32 * 1024), output(64 * 1024);
    uint32_t remaining = entry.packedSize, crc = crc32(0, nullptr, 0);
    uint64_t written = 0;
    bool finished = false;

    const auto emit = [&](const uint8_t *data, size_t size) {
        written += size;
        if (written > entry.size)
            return false;
        crc = crc32(crc, data, static_cast<uInt>(size));
        return fwrite(data, 1, size, out) == size;
    };

    while (ok && !finished && remaining > 0) {
        const size_t count = std::min<size_t>(remaining, input.size());
        if (fread(input.data(), 1, count, m_file) != count) {
            ok = false;
            break;
        }
        remaining -= count;
        if (!inflating) {
            ok = emit(input.data(), count);
            continue;
        }
        stream.next_in = input.data();
        stream.avail_in = static_cast<uInt>(count);
        do {
            stream.next_out = output.data();
            stream.avail_out = static_cast<uInt>(output.size());
            const int rc = inflate(&stream, Z_NO_FLUSH);
            if (rc != Z_OK && rc != Z_STREAM_END && rc != Z_BUF_ERROR) {
                ok = false;
                break;
            }
            ok = emit(output.data(), output.size() - stream.avail_out);
            finished = rc == Z_STREAM_END;
        } while (ok && !finished && stream.avail_out == 0);
    }

    if (inflating)
        inflateEnd(&stream);
    ok = ok && (!inflating || finished) && written == entry.size && crc == entry.crc;
    if (fclose(out) != 0)
        ok = false;
    if (!ok)
        files::Remove(destination);
    return ok;
}
