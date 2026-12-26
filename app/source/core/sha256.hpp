#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

class Sha256 {
public:
    void Update(const void *data, size_t size);
    std::string HexDigest(); // Call once, at the end

private:
    void Block(const uint8_t *data);
    std::array<uint32_t, 8> m_state = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::array<uint8_t, 64> m_buffer = {};
    size_t m_used = 0;
    uint64_t m_total = 0;
};
