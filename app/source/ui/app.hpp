// Window, navigation and the building blocks shared by every page.
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "../core/platform.hpp"
#include "../core/strings.hpp"
#include "canvas.hpp"

namespace theme {
constexpr Color Background = Rgb(0x10131A), Sidebar = Rgb(0x171B25), Card = Rgb(0x1F2431), CardActive = Rgb(0x2A3142), Line = Rgb(0x2C3344);
constexpr Color White = Rgb(0xF4F7FB), Dim = Rgb(0x9AA6BA), Faint = Rgb(0x5B667A);
constexpr Color Teal = Rgb(0x2BD4BD), Blue = Rgb(0x4C7DFF), Green = Rgb(0x4ADE80), Amber = Rgb(0xFBBF24), Red = Rgb(0xF87171);
} // namespace theme

// The part of the screen a page draws in
struct Area {
    int x, y, width, height;
    bool Contains(int px, int py) const { return px >= x && px < x + width && py >= y && py < y + height; }
};

struct Hint {
    const char *button;
    Text text;
};

class Page {
public:
    virtual ~Page() = default;
    virtual std::string Title() const = 0;
    virtual void Enter() {}   // Shown, or shown again after a page above it closed
    virtual void Leave() {}
    virtual void Update(const platform::Input &input, bool focused) = 0;
    virtual void Tap(int, int) {}
    virtual void Drag(int) {} // Vertical movement of the finger
    virtual void Draw(const Area &area, bool focused) = 0;
    virtual std::vector<Hint> Hints() const = 0;
    virtual bool TakesAllButtons() const { return false; }
    virtual bool CanClose() { return true; } // A page may ask first, and close itself later
};

struct Row {
    enum class Kind { Action, Toggle, Value, Header, Note };
    Kind kind = Kind::Action;
    std::string title;
    std::string help;
    std::string value;
    bool on = false;
    float level = -1;                    // 0-1 draws a level bar next to the value
    Color accent = theme::White;
    std::function<void()> activate;
    std::function<void(int)> adjust;     // -1 or 1

    bool IsSelectable() const { return kind != Kind::Header && kind != Kind::Note; }
};

// A scrolling list. Pages describe their rows and the list does the rest.
class ListPage : public Page {
public:
    void Enter() override { Refresh(); }
    void Update(const platform::Input &input, bool focused) override;
    void Tap(int x, int y) override;
    void Drag(int delta) override;
    void Draw(const Area &area, bool focused) override;
    std::vector<Hint> Hints() const override;

protected:
    virtual std::vector<Row> Build() = 0;
    virtual double RefreshInterval() const { return 1; } // Seconds
    void Refresh();

private:
    int RowHeight(const Row &row) const;
    void Move(int step);
    void ShowSelected();

    std::vector<Row> m_rows;
    int m_selected = -1;
    float m_scroll = 0;
    Area m_area = {320, 88, 936, 560};
    double m_lastRefresh = 0;
};

namespace app {

enum class Tone { Info, Good, Bad };

void Run();
void Open(std::unique_ptr<Page> page);
void Close(); // The page on top
void FocusSidebar();
void Toast(const std::string &text, Tone tone = Tone::Info);
void Ask(const std::string &text, Text yes, std::function<void()> onYes, bool dangerous = false);
void Tell(const std::string &text);
void Pick(const std::string &title, const std::vector<std::string> &options, int selected, std::function<void(int)> onPick);
void NeedsReboot();
// Draws a progress window right away. A negative fraction means unknown. Returns false when the user cancels.
bool Progress(const std::string &text, float fraction, bool cancellable);
void Frame(); // One pass of input, update and drawing: used by Run and by the tests
void Start();

} // namespace app

void DrawButton(float x, float y, const std::string &label); // Round button symbol
