// Software renderer: anti-aliased shapes and text on a 1280x720 RGBA image.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Color {
    uint8_t r = 0, g = 0, b = 0, a = 255;
    constexpr Color WithAlpha(uint8_t alpha) const { return {r, g, b, alpha}; }
};
constexpr Color Rgb(uint32_t hex, uint8_t alpha = 255) {
    return {static_cast<uint8_t>(hex >> 16), static_cast<uint8_t>(hex >> 8), static_cast<uint8_t>(hex), alpha};
}

enum class Align { Left, Center, Right };

namespace canvas {

constexpr int Width = 1280;
constexpr int Height = 720;

bool Init(const uint8_t *font);
const uint32_t *Pixels();

void SetClip(int x, int y, int width, int height);
void ResetClip();

void Clear(Color color);
void Rect(float x, float y, float width, float height, Color color);
void RoundRect(float x, float y, float width, float height, float radius, Color color);
void RoundRectGradient(float x, float y, float width, float height, float radius, Color left, Color right);
void RoundFrame(float x, float y, float width, float height, float radius, float thickness, Color color);
void Circle(float x, float y, float radius, Color color);
void Ring(float x, float y, float radius, float thickness, Color color);
void Line(float x1, float y1, float x2, float y2, float thickness, Color color);
void Image(int x, int y, int width, int height, const uint8_t *rgba);

// "y" is the vertical centre of the line
void Print(float x, float y, float size, const std::string &text, Color color, Align align = Align::Left);
float TextWidth(const std::string &text, float size);
std::string Ellipsize(const std::string &text, float size, float width);
std::vector<std::string> Wrap(const std::string &text, float size, float width);

} // namespace canvas
