#include "canvas.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../../../third_party/stb/stb_truetype.h"
#pragma GCC diagnostic pop

namespace canvas {

namespace {

uint32_t g_pixels[Width * Height];
int g_left = 0, g_top = 0, g_right = Width, g_bottom = Height;
stbtt_fontinfo g_font;

struct Glyph {
    int width = 0, height = 0, offsetX = 0, offsetY = 0;
    float advance = 0;
    std::vector<uint8_t> coverage;
};
std::unordered_map<uint64_t, Glyph> g_glyphs;

inline void Blend(int x, int y, Color color, float coverage) {
    const int alpha = static_cast<int>(color.a * coverage + 0.5f);
    if (alpha <= 0)
        return;
    uint8_t *pixel = reinterpret_cast<uint8_t *>(&g_pixels[y * Width + x]);
    const int rest = 255 - alpha;
    pixel[0] = static_cast<uint8_t>((color.r * alpha + pixel[0] * rest + 127) / 255);
    pixel[1] = static_cast<uint8_t>((color.g * alpha + pixel[1] * rest + 127) / 255);
    pixel[2] = static_cast<uint8_t>((color.b * alpha + pixel[2] * rest + 127) / 255);
    pixel[3] = 255;
}

// Draws every pixel whose signed distance to the shape is negative, with a one pixel soft edge
template <typename Distance, typename Paint>
void Fill(float left, float top, float right, float bottom, const Distance &distance, const Paint &paint) {
    const int x1 = std::max(g_left, static_cast<int>(std::floor(left))), x2 = std::min(g_right, static_cast<int>(std::ceil(right)));
    const int y1 = std::max(g_top, static_cast<int>(std::floor(top))), y2 = std::min(g_bottom, static_cast<int>(std::ceil(bottom)));
    for (int y = y1; y < y2; y++) {
        for (int x = x1; x < x2; x++) {
            const float coverage = std::clamp(0.5f - distance(x + 0.5f, y + 0.5f), 0.0f, 1.0f);
            if (coverage > 0)
                Blend(x, y, paint(x), coverage);
        }
    }
}

auto RoundDistance(float x, float y, float width, float height, float radius) {
    const float halfW = width / 2, halfH = height / 2, cx = x + halfW, cy = y + halfH;
    radius = std::min({radius, halfW, halfH});
    return [=](float px, float py) {
        const float dx = std::fabs(px - cx) - halfW + radius, dy = std::fabs(py - cy) - halfH + radius;
        if (dx <= 0 || dy <= 0)
            return std::max(dx, dy) - radius;
        return std::sqrt(dx * dx + dy * dy) - radius;
    };
}

uint32_t NextCodepoint(const std::string &text, size_t *at) {
    const auto byte = [&](size_t i) { return i < text.size() ? static_cast<uint8_t>(text[i]) : 0; };
    const uint8_t first = byte(*at);
    const int extra = first >= 0xF0 ? 3 : first >= 0xE0 ? 2 : first >= 0xC0 ? 1 : 0;
    uint32_t cp = extra == 3 ? first & 0x07 : extra == 2 ? first & 0x0F : extra == 1 ? first & 0x1F : first;
    (*at)++;
    if (first >= 0x80 && extra == 0)
        return '?';
    for (int i = 0; i < extra; i++) {
        if ((byte(*at) & 0xC0) != 0x80)
            return '?';
        cp = cp << 6 | (byte(*at) & 0x3F);
        (*at)++;
    }
    return cp;
}

const Glyph &GetGlyph(uint32_t cp, float size) {
    const uint64_t key = uint64_t(cp) << 32 | static_cast<uint32_t>(size * 4);
    const auto found = g_glyphs.find(key);
    if (found != g_glyphs.end())
        return found->second;
    if (g_glyphs.size() > 2000)
        g_glyphs.clear();
    Glyph &glyph = g_glyphs[key];
    const float scale = stbtt_ScaleForMappingEmToPixels(&g_font, size);
    int advance = 0, bearing = 0;
    stbtt_GetCodepointHMetrics(&g_font, static_cast<int>(cp), &advance, &bearing);
    glyph.advance = advance * scale;
    unsigned char *bitmap = stbtt_GetCodepointBitmap(&g_font, scale, scale, static_cast<int>(cp), &glyph.width, &glyph.height, &glyph.offsetX, &glyph.offsetY);
    if (bitmap) {
        glyph.coverage.assign(bitmap, bitmap + glyph.width * glyph.height);
        stbtt_FreeBitmap(bitmap, nullptr);
    }
    return glyph;
}

} // namespace

bool Init(const uint8_t *font) { return font && stbtt_InitFont(&g_font, font, stbtt_GetFontOffsetForIndex(font, 0)); }
const uint32_t *Pixels() { return g_pixels; }

void SetClip(int x, int y, int width, int height) {
    g_left = std::max(0, x);
    g_top = std::max(0, y);
    g_right = std::min(Width, x + width);
    g_bottom = std::min(Height, y + height);
}
void ResetClip() { SetClip(0, 0, Width, Height); }

void Clear(Color color) {
    uint32_t value;
    const uint8_t bytes[4] = {color.r, color.g, color.b, 255};
    std::memcpy(&value, bytes, sizeof(value));
    std::fill_n(g_pixels, Width * Height, value);
}

void Rect(float x, float y, float width, float height, Color color) {
    const int x1 = std::max(g_left, static_cast<int>(x)), x2 = std::min(g_right, static_cast<int>(x + width));
    const int y1 = std::max(g_top, static_cast<int>(y)), y2 = std::min(g_bottom, static_cast<int>(y + height));
    for (int py = y1; py < y2; py++)
        for (int px = x1; px < x2; px++)
            Blend(px, py, color, 1);
}

void RoundRect(float x, float y, float width, float height, float radius, Color color) {
    Fill(x - 1, y - 1, x + width + 1, y + height + 1, RoundDistance(x, y, width, height, radius), [color](int) { return color; });
}

void RoundRectGradient(float x, float y, float width, float height, float radius, Color left, Color right) {
    Fill(x - 1, y - 1, x + width + 1, y + height + 1, RoundDistance(x, y, width, height, radius), [=](int px) {
        const float t = std::clamp((px - x) / width, 0.0f, 1.0f);
        const auto mix = [t](uint8_t a, uint8_t b) { return static_cast<uint8_t>(a + (b - a) * t); };
        return Color{mix(left.r, right.r), mix(left.g, right.g), mix(left.b, right.b), mix(left.a, right.a)};
    });
}

void RoundFrame(float x, float y, float width, float height, float radius, float thickness, Color color) {
    const auto outer = RoundDistance(x, y, width, height, radius);
    Fill(x - 1, y - 1, x + width + 1, y + height + 1, [=](float px, float py) {
        const float distance = outer(px, py);
        return std::max(distance, -distance - thickness);
    }, [color](int) { return color; });
}

void Circle(float x, float y, float radius, Color color) { RoundRect(x - radius, y - radius, radius * 2, radius * 2, radius, color); }
void Ring(float x, float y, float radius, float thickness, Color color) {
    RoundFrame(x - radius, y - radius, radius * 2, radius * 2, radius, thickness, color);
}

void Line(float x1, float y1, float x2, float y2, float thickness, Color color) {
    const float half = thickness / 2, dx = x2 - x1, dy = y2 - y1, length = dx * dx + dy * dy;
    Fill(std::min(x1, x2) - half - 1, std::min(y1, y2) - half - 1, std::max(x1, x2) + half + 1, std::max(y1, y2) + half + 1, [=](float px, float py) {
        const float t = length > 0 ? std::clamp(((px - x1) * dx + (py - y1) * dy) / length, 0.0f, 1.0f) : 0.0f;
        return std::hypot(px - x1 - t * dx, py - y1 - t * dy) - half;
    }, [color](int) { return color; });
}

void Image(int x, int y, int width, int height, const uint8_t *rgba) {
    for (int py = std::max(y, g_top); py < std::min(y + height, g_bottom); py++) {
        for (int px = std::max(x, g_left); px < std::min(x + width, g_right); px++) {
            const uint8_t *source = rgba + ((py - y) * width + px - x) * 4;
            Blend(px, py, {source[0], source[1], source[2], source[3]}, 1);
        }
    }
}

void Print(float x, float y, float size, const std::string &text, Color color, Align align) {
    if (align != Align::Left)
        x -= align == Align::Right ? TextWidth(text, size) : TextWidth(text, size) / 2;
    const int baseline = static_cast<int>(std::lround(y + size * 0.36f));
    size_t at = 0;
    while (at < text.size()) {
        const Glyph &glyph = GetGlyph(NextCodepoint(text, &at), size);
        const int left = static_cast<int>(std::lround(x)) + glyph.offsetX, top = baseline + glyph.offsetY;
        for (int gy = std::max(0, g_top - top); gy < std::min(glyph.height, g_bottom - top); gy++)
            for (int gx = std::max(0, g_left - left); gx < std::min(glyph.width, g_right - left); gx++)
                if (const uint8_t coverage = glyph.coverage[gy * glyph.width + gx])
                    Blend(left + gx, top + gy, color, coverage / 255.0f);
        x += glyph.advance;
    }
}

float TextWidth(const std::string &text, float size) {
    float width = 0;
    size_t at = 0;
    while (at < text.size())
        width += GetGlyph(NextCodepoint(text, &at), size).advance;
    return width;
}

std::string Ellipsize(const std::string &text, float size, float width) {
    if (TextWidth(text, size) <= width)
        return text;
    const std::string dots = "...";
    float used = TextWidth(dots, size);
    size_t at = 0;
    while (at < text.size()) {
        size_t next = at;
        used += GetGlyph(NextCodepoint(text, &next), size).advance;
        if (used > width)
            break;
        at = next;
    }
    return text.substr(0, at) + dots;
}

std::vector<std::string> Wrap(const std::string &text, float size, float width) {
    std::vector<std::string> lines;
    std::string line;
    float used = 0;
    size_t at = 0, breakAt = std::string::npos;
    while (at < text.size()) {
        const size_t start = at;
        const uint32_t cp = NextCodepoint(text, &at);
        if (cp == '\n') {
            lines.push_back(line);
            line.clear();
            used = 0;
            breakAt = std::string::npos;
            continue;
        }
        const float advance = GetGlyph(cp, size).advance;
        if (used + advance > width && !line.empty()) {
            if (cp == ' ') {
                lines.push_back(line);
                line.clear();
                used = 0;
                breakAt = std::string::npos;
                continue;
            }
            const std::string rest = breakAt == std::string::npos ? "" : line.substr(breakAt + 1);
            lines.push_back(breakAt == std::string::npos ? line : line.substr(0, breakAt));
            line = rest;
            used = TextWidth(line, size);
            breakAt = std::string::npos;
        }
        if (cp == ' ')
            breakAt = line.size();
        line += text.substr(start, at - start);
        used += advance;
    }
    if (!line.empty() || lines.empty())
        lines.push_back(line);
    return lines;
}

} // namespace canvas
