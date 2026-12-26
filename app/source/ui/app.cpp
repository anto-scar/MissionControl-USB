#include "app.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "../pages/pages.hpp"
#include "logo.hpp"

using namespace theme;

namespace {

constexpr int SidebarWidth = 296, HeaderHeight = 76, FooterHeight = 56, ItemHeight = 58;
constexpr Area Content = {SidebarWidth + 24, HeaderHeight + 12, canvas::Width - SidebarWidth - 48, canvas::Height - HeaderHeight - FooterHeight - 24};
constexpr int TapDistance = 14;

struct Dialog {
    std::string title;
    std::vector<std::string> options;
    int selected = 0;
    bool isList = false;
    bool dangerous = false;
    std::function<void(int)> done;
    std::vector<Area> areas;
    int first = 0;
};

struct {
    std::vector<std::unique_ptr<Page>> stack; // stack[0] is the page chosen in the sidebar
    std::vector<std::unique_ptr<Page>> closed; // Freed at the end of the frame: a page may close itself
    std::unique_ptr<Dialog> dialog;
    int section = 0;
    bool inContent = false;
    bool quit = false;
    bool reboot = false;
    std::string toast;
    app::Tone toastTone = app::Tone::Info;
    double toastEnd = 0;
    bool touching = false, dragging = false;
    int startX = 0, startY = 0, lastX = 0, lastY = 0;
} g;

Color ToneColor(app::Tone tone) { return tone == app::Tone::Good ? Green : tone == app::Tone::Bad ? Red : Teal; }

void SelectSection(int section) {
    if (section == g.section && !g.stack.empty())
        return;
    while (!g.stack.empty()) {
        g.stack.back()->Leave();
        g.closed.push_back(std::move(g.stack.back()));
        g.stack.pop_back();
    }
    g.section = section;
    g.stack.push_back(pages::Create(section));
    g.stack.back()->Enter();
}

// Leaves the sidebar's page only when no page in the stack objects
void RequestSection(int section) {
    if (section != g.section && !g.stack.empty() && !g.stack.back()->CanClose())
        return;
    SelectSection(section);
}

void GoBack() {
    if (g.stack.size() > 1) {
        if (g.stack.back()->CanClose())
            app::Close();
    } else {
        g.inContent = false;
    }
}

void FinishDialog(int choice) {
    const std::unique_ptr<Dialog> dialog = std::move(g.dialog);
    if (dialog->done)
        dialog->done(choice);
    if (!g.dialog)
        g.stack.back()->Enter(); // The answer may have changed what the page shows
}

void UpdateDialog(const platform::Input &input) {
    Dialog &dialog = *g.dialog;
    const int count = static_cast<int>(dialog.options.size());
    const uint32_t back = dialog.isList ? platform::Up : platform::Left, next = dialog.isList ? platform::Down : platform::Right;
    if (input.down & back)
        dialog.selected = (dialog.selected + count - 1) % count;
    if (input.down & next)
        dialog.selected = (dialog.selected + 1) % count;
    if (input.down & platform::A)
        FinishDialog(dialog.selected);
    else if (input.down & platform::B)
        FinishDialog(-1);
}

void TapDialog(int x, int y) {
    for (size_t i = 0; i < g.dialog->areas.size(); i++) {
        if (g.dialog->areas[i].Contains(x, y)) {
            FinishDialog(static_cast<int>(i) + (g.dialog->isList ? g.dialog->first : 0));
            return;
        }
    }
    if (g.dialog->isList)
        FinishDialog(-1);
}

void DrawDialog() {
    Dialog &dialog = *g.dialog;
    canvas::Rect(0, 0, canvas::Width, canvas::Height, Rgb(0x000000, 160));
    dialog.areas.clear();
    if (dialog.isList) {
        constexpr int Visible = 9, Height = 48, Width = 560;
        const int count = static_cast<int>(dialog.options.size()), shown = std::min(count, Visible);
        dialog.first = std::clamp(dialog.selected - Visible / 2, 0, std::max(0, count - Visible));
        const auto title = canvas::Wrap(dialog.title, 26, Width - 64);
        const int height = 44 + static_cast<int>(title.size()) * 34 + shown * Height + 24;
        const int x = (canvas::Width - Width) / 2;
        int y = (canvas::Height - height) / 2;
        canvas::RoundRect(x, y, Width, height, 20, Card);
        y += 40;
        for (const std::string &line : title) {
            canvas::Print(x + 32, y, 26, line, White);
            y += 34;
        }
        for (int i = dialog.first; i < dialog.first + shown; i++) {
            const Area area = {x + 16, y - 8, Width - 32, Height};
            if (i == dialog.selected)
                canvas::RoundRectGradient(area.x, area.y, area.width, area.height, 12, Teal.WithAlpha(210), Blue.WithAlpha(230));
            canvas::Print(area.x + 20, area.y + area.height / 2.0f, 23, dialog.options[i], White);
            dialog.areas.push_back(area);
            y += Height;
        }
        if (count > shown) {
            const float track = shown * Height, thumb = track * shown / count;
            canvas::RoundRect(x + Width - 10, y - 8 - track + (track - thumb) * dialog.first / (count - shown), 4, thumb, 2, Faint);
        }
        return;
    }

    constexpr int Width = 760;
    const auto lines = canvas::Wrap(dialog.title, 25, Width - 88);
    const int height = 52 + static_cast<int>(lines.size()) * 35 + 100;
    const int x = (canvas::Width - Width) / 2, y = (canvas::Height - height) / 2;
    canvas::RoundRect(x, y, Width, height, 20, Card);
    float lineY = y + 56;
    for (const std::string &line : lines) {
        canvas::Print(x + 44, lineY, 25, line, White);
        lineY += 35;
    }
    const int count = static_cast<int>(dialog.options.size()), buttonWidth = 220;
    for (int i = 0; i < count; i++) {
        const Area area = {x + Width - 32 - (count - i) * (buttonWidth + 12) + 12, y + height - 80, buttonWidth, 52};
        const bool selected = i == dialog.selected;
        if (selected && dialog.dangerous && i == 1)
            canvas::RoundRect(area.x, area.y, area.width, area.height, 14, Rgb(0xDC4646));
        else if (selected)
            canvas::RoundRectGradient(area.x, area.y, area.width, area.height, 14, Teal.WithAlpha(210), Blue.WithAlpha(230));
        else
            canvas::RoundRect(area.x, area.y, area.width, area.height, 14, CardActive);
        canvas::Print(area.x + area.width / 2.0f, area.y + area.height / 2.0f, 23, dialog.options[i], White, Align::Center);
        dialog.areas.push_back(area);
    }
}

void DrawSidebar() {
    canvas::Rect(0, 0, SidebarWidth, canvas::Height, Sidebar);
    canvas::Image(20, 14, LogoSize, LogoSize, LogoPixels);
    canvas::Print(82, 30, 21, "Controller", White);
    canvas::Print(82, 54, 21, "Manager", Dim);
    for (int i = 0; i < pages::Count; i++) {
        const float y = HeaderHeight + 12 + i * ItemHeight;
        const bool selected = i == g.section;
        if (selected && !g.inContent)
            canvas::RoundRectGradient(12, y, SidebarWidth - 24, ItemHeight - 6, 14, Teal.WithAlpha(210), Blue.WithAlpha(230));
        else if (selected)
            canvas::RoundRect(12, y, SidebarWidth - 24, ItemHeight - 6, 14, CardActive);
        if (selected && g.inContent)
            canvas::RoundRect(12, y + 14, 4, ItemHeight - 34, 2, Teal);
        canvas::Print(34, y + (ItemHeight - 6) / 2.0f, 23, Tr(pages::Name(i)), selected ? White : Dim);
    }
}

void DrawFooter() {
    const float y = canvas::Height - FooterHeight / 2.0f;
    canvas::Rect(SidebarWidth + 24, canvas::Height - FooterHeight, canvas::Width - SidebarWidth - 48, 1, Line);
    std::vector<Hint> hints;
    if (g.dialog)
        hints = {{"A", Text::HintSelect}, {"B", Text::HintBack}};
    else if (g.inContent)
        hints = g.stack.back()->Hints();
    else
        hints = {{"A", Text::HintOpen}, {"+", Text::HintExit}};
    float x = canvas::Width - 28;
    for (auto hint = hints.rbegin(); hint != hints.rend(); ++hint) {
        const std::string text = Tr(hint->text);
        x -= canvas::TextWidth(text, 20);
        canvas::Print(x, y, 20, text, Dim);
        x -= 24;
        DrawButton(x, y, hint->button);
        x -= 38;
    }
    if (g.reboot) {
        canvas::Circle(SidebarWidth + 34, y, 5, Amber);
        canvas::Print(SidebarWidth + 50, y, 19, canvas::Ellipsize(Tr(Text::RebootNeeded), 19, x - SidebarWidth - 60), Amber);
    }
}

void DrawToast() {
    if (g.toast.empty() || platform::Seconds() > g.toastEnd)
        return;
    const auto lines = canvas::Wrap(g.toast, 22, 640);
    float width = 0;
    for (const std::string &line : lines)
        width = std::max(width, canvas::TextWidth(line, 22));
    const float height = 28 + lines.size() * 30, x = SidebarWidth + (canvas::Width - SidebarWidth - width) / 2, y = canvas::Height - FooterHeight - 16 - height;
    canvas::RoundRect(x - 34, y, width + 60, height, 16, Rgb(0x323B50));
    canvas::Circle(x - 14, y + height / 2, 5, ToneColor(g.toastTone));
    for (size_t i = 0; i < lines.size(); i++)
        canvas::Print(x, y + 29 + i * 30, 22, lines[i], White);
}

void DrawAll() {
    canvas::ResetClip();
    canvas::Clear(Background);
    DrawSidebar();
    Page &page = *g.stack.back();
    canvas::Print(Content.x + 4, HeaderHeight / 2.0f + 2, 32, canvas::Ellipsize(page.Title(), 32, Content.width), White);
    page.Draw(Content, g.inContent && !g.dialog);
    canvas::ResetClip();
    DrawFooter();
    DrawToast();
    if (g.dialog)
        DrawDialog();
}

void HandleTap(int x, int y) {
    if (g.dialog)
        return TapDialog(x, y);
    if (x < SidebarWidth) {
        const int item = (y - HeaderHeight - 12) / ItemHeight;
        if (y >= HeaderHeight + 12 && item < pages::Count) {
            RequestSection(item);
            if (!g.dialog)
                g.inContent = true;
        }
        return;
    }
    if (y >= canvas::Height - FooterHeight) {
        if (x > canvas::Width - 220) // The last hint is always "back" or "exit"
            g.inContent ? GoBack() : static_cast<void>(g.quit = true);
        return;
    }
    g.inContent = true;
    g.stack.back()->Tap(x, y);
}

void HandleTouch(const platform::Input &input) {
    if (input.touching && !g.touching) {
        g.startX = g.lastX = input.x;
        g.startY = g.lastY = input.y;
        g.dragging = false;
    } else if (input.touching) {
        if (std::abs(input.x - g.startX) > TapDistance || std::abs(input.y - g.startY) > TapDistance)
            g.dragging = true;
        if (g.dragging && !g.dialog && g.startX >= SidebarWidth && input.y != g.lastY)
            g.stack.back()->Drag(input.y - g.lastY);
        g.lastX = input.x;
        g.lastY = input.y;
    } else if (g.touching && !g.dragging) {
        g.touching = false;
        HandleTap(g.startX, g.startY);
    }
    g.touching = input.touching;
}

void HandleButtons(const platform::Input &input) {
    if (g.dialog)
        return UpdateDialog(input);
    if (g.inContent) {
        const size_t depth = g.stack.size();
        Page *page = g.stack.back().get();
        page->Update(input, true);
        const bool changed = g.stack.size() != depth || g.dialog || g.stack.back().get() != page;
        if (!changed && !page->TakesAllButtons() && (input.down & platform::B))
            GoBack();
        return;
    }
    if (input.down & platform::Up)
        RequestSection((g.section + pages::Count - 1) % pages::Count);
    if (input.down & platform::Down)
        RequestSection((g.section + 1) % pages::Count);
    if (input.down & (platform::A | platform::Right))
        g.inContent = true;
    if (input.down & platform::Plus)
        g.quit = true;
    platform::Input none;
    g.stack.back()->Update(none, false);
}

} // namespace

void DrawButton(float x, float y, const std::string &label) {
    const float width = label.size() > 1 ? canvas::TextWidth(label, 16) + 16 : 26;
    canvas::RoundRect(x + 13 - width, y - 13, width, 26, 13, Dim);
    canvas::Print(x + 13 - width / 2, y, 17, label, Background, Align::Center);
}

namespace app {

void Open(std::unique_ptr<Page> page) {
    g.stack.back()->Leave();
    g.stack.push_back(std::move(page));
    g.stack.back()->Enter();
    g.inContent = true;
}

void Close() {
    if (g.stack.size() < 2)
        return;
    g.stack.back()->Leave();
    g.closed.push_back(std::move(g.stack.back()));
    g.stack.pop_back();
    g.stack.back()->Enter();
}

void FocusSidebar() { g.inContent = false; }

void Toast(const std::string &text, Tone tone) {
    g.toast = text;
    g.toastTone = tone;
    g.toastEnd = platform::Seconds() + 4;
}

void Ask(const std::string &text, Text yes, std::function<void()> onYes, bool dangerous) {
    g.dialog = std::make_unique<Dialog>();
    g.dialog->title = text;
    g.dialog->options = {Tr(Text::Cancel), Tr(yes)};
    g.dialog->selected = dangerous ? 0 : 1;
    g.dialog->dangerous = dangerous;
    g.dialog->done = [onYes = std::move(onYes)](int choice) {
        if (choice == 1)
            onYes();
    };
}

void Tell(const std::string &text) {
    g.dialog = std::make_unique<Dialog>();
    g.dialog->title = text;
    g.dialog->options = {Tr(Text::Ok)};
}

void Pick(const std::string &title, const std::vector<std::string> &options, int selected, std::function<void(int)> onPick) {
    g.dialog = std::make_unique<Dialog>();
    g.dialog->title = title;
    g.dialog->options = options;
    g.dialog->selected = std::clamp(selected, 0, static_cast<int>(options.size()) - 1);
    g.dialog->isList = true;
    g.dialog->done = [onPick = std::move(onPick)](int choice) {
        if (choice >= 0)
            onPick(choice);
    };
}

void NeedsReboot() { g.reboot = true; }

bool Progress(const std::string &text, float fraction, bool cancellable) {
    platform::Input input;
    platform::Poll(&input);
    DrawAll();
    constexpr int Width = 640, Height = 180, X = (canvas::Width - Width) / 2, Y = (canvas::Height - Height) / 2;
    canvas::Rect(0, 0, canvas::Width, canvas::Height, Rgb(0x000000, 160));
    canvas::RoundRect(X, Y, Width, Height, 20, Card);
    canvas::Print(X + 40, Y + 50, 25, text, White);
    canvas::RoundRect(X + 40, Y + 90, Width - 80, 12, 6, CardActive);
    if (fraction >= 0) {
        canvas::RoundRectGradient(X + 40, Y + 90, std::max(12.0f, (Width - 80) * std::min(fraction, 1.0f)), 12, 6, Teal, Blue);
    } else {
        const float t = static_cast<float>(0.5 - 0.5 * std::cos(platform::Seconds() * 3));
        canvas::RoundRectGradient(X + 40 + (Width - 240) * t, Y + 90, 160, 12, 6, Teal, Blue);
    }
    if (cancellable) {
        DrawButton(X + 53, Y + 140, "B");
        canvas::Print(X + 76, Y + 140, 20, Tr(Text::Cancel), Dim);
    }
    platform::Present(canvas::Pixels());
    const bool tapped = input.touching && input.x >= X && input.x < X + 240 && input.y >= Y + 115 && input.y < Y + Height;
    return !(cancellable && ((input.down & platform::B) || tapped));
}

void Start() {
    LoadLanguage();
    g.section = -1;
    SelectSection(0);
}

void Frame() {
    platform::Input input;
    platform::Poll(&input);
    HandleTouch(input);
    HandleButtons(input);
    DrawAll();
    g.closed.clear();
    platform::Present(canvas::Pixels());
}

void Run() {
    Start();
    pages::OnStart();
    while (!g.quit && platform::Running())
        Frame();
    while (!g.stack.empty()) {
        g.stack.back()->Leave();
        g.stack.pop_back();
    }
}

} // namespace app

// ---------------------------------------------------------------- lists

int ListPage::RowHeight(const Row &row) const {
    if (row.kind == Row::Kind::Header)
        return 50;
    if (row.kind == Row::Kind::Note)
        return 34 + static_cast<int>(canvas::Wrap(row.title, 21, m_area.width - 76).size()) * 29 + 12;
    return (row.help.empty() ? 64 : 84) + 8;
}

void ListPage::Refresh() {
    m_rows = Build();
    m_lastRefresh = platform::Seconds();
    const int count = static_cast<int>(m_rows.size());
    m_selected = std::clamp(m_selected, 0, std::max(0, count - 1));
    if (count > 0 && !m_rows[m_selected].IsSelectable()) {
        const auto usable = [](const Row &row) { return row.IsSelectable(); };
        auto found = std::find_if(m_rows.begin() + m_selected, m_rows.end(), usable);
        if (found == m_rows.end())
            found = std::find_if(m_rows.begin(), m_rows.end(), usable);
        m_selected = found == m_rows.end() ? 0 : static_cast<int>(found - m_rows.begin());
    }
    Drag(0);
}

void ListPage::Move(int step) {
    int next = m_selected + step;
    while (next >= 0 && next < static_cast<int>(m_rows.size()) && !m_rows[next].IsSelectable())
        next += step;
    if (next >= 0 && next < static_cast<int>(m_rows.size()))
        m_selected = next;
    ShowSelected();
}

void ListPage::ShowSelected() {
    float top = 0;
    for (int i = 0; i < m_selected; i++)
        top += RowHeight(m_rows[i]);
    // The first and last row also bring the headers and notes around them into view
    const bool first = std::none_of(m_rows.begin(), m_rows.begin() + m_selected, [](const Row &row) { return row.IsSelectable(); });
    const bool last = std::none_of(m_rows.begin() + m_selected + 1, m_rows.end(), [](const Row &row) { return row.IsSelectable(); });
    const float bottom = last ? 1e6f : top + RowHeight(m_rows[m_selected]) + 24;
    m_scroll = std::max(m_scroll, bottom - m_area.height);
    m_scroll = std::min(m_scroll, first ? 0 : top - 50);
    Drag(0);
}

void ListPage::Drag(int delta) {
    float total = 0;
    for (const Row &row : m_rows)
        total += RowHeight(row);
    m_scroll = std::clamp(m_scroll - delta, 0.0f, std::max(0.0f, total - m_area.height));
}

void ListPage::Update(const platform::Input &input, bool focused) {
    if (platform::Seconds() - m_lastRefresh > RefreshInterval())
        Refresh();
    if (!focused || m_rows.empty())
        return;
    if (input.down & platform::Up)
        Move(-1);
    if (input.down & platform::Down)
        Move(1);
    // A copy: the action may rebuild the rows it belongs to
    const Row row = m_rows[m_selected];
    if (!row.IsSelectable())
        return;
    if ((input.down & (platform::Left | platform::Right)) && row.adjust) {
        row.adjust(input.down & platform::Left ? -1 : 1);
        Refresh();
    } else if ((input.down & platform::A) && row.activate) {
        row.activate();
        Refresh();
    }
}

void ListPage::Tap(int x, int y) {
    float top = m_area.y - m_scroll;
    for (size_t i = 0; i < m_rows.size(); i++) {
        const int height = RowHeight(m_rows[i]);
        if (m_rows[i].IsSelectable() && y >= top && y < top + height - 8 && x >= m_area.x) {
            m_selected = static_cast<int>(i);
            const Row row = m_rows[i];
            if (row.adjust && x > m_area.x + m_area.width - 320) {
                row.adjust(x < m_area.x + m_area.width - 160 ? -1 : 1);
                Refresh();
            } else if (row.activate) {
                row.activate();
                Refresh();
            }
            return;
        }
        top += height;
    }
}

void ListPage::Draw(const Area &area, bool focused) {
    m_area = area;
    canvas::SetClip(area.x, area.y, area.width, area.height);
    float y = area.y - m_scroll, total = 0;
    for (size_t i = 0; i < m_rows.size(); i++) {
        const Row &row = m_rows[i];
        const float height = RowHeight(row), cardHeight = height - 8, middle = y + cardHeight / 2, right = area.x + area.width - 24;
        const float rowTop = y;
        y += height;
        total += height;
        if (rowTop > area.y + area.height || y < area.y)
            continue;
        if (row.kind == Row::Kind::Header) {
            canvas::Print(area.x + 6, rowTop + 28, 20, row.title, Teal);
            continue;
        }
        if (row.kind == Row::Kind::Note) {
            canvas::RoundRect(area.x, rowTop, area.width, height - 12, 14, Card);
            canvas::RoundRect(area.x + 14, rowTop + 16, 4, height - 44, 2, row.accent);
            float lineY = rowTop + 32;
            for (const std::string &line : canvas::Wrap(row.title, 21, area.width - 76)) {
                canvas::Print(area.x + 36, lineY, 21, line, White);
                lineY += 29;
            }
            continue;
        }

        const bool selected = focused && static_cast<int>(i) == m_selected;
        canvas::RoundRect(area.x, rowTop, area.width, cardHeight, 14, selected ? CardActive : Card);
        if (selected)
            canvas::RoundFrame(area.x + 1, rowTop + 1, area.width - 2, cardHeight - 2, 13, 2, Teal);

        float valueLeft = right;
        if (row.kind == Row::Kind::Toggle) {
            valueLeft = right - 64;
            if (row.on)
                canvas::RoundRectGradient(right - 60, middle - 16, 60, 32, 16, Teal, Blue);
            else
                canvas::RoundRect(right - 60, middle - 16, 60, 32, 16, Faint);
            canvas::Circle(row.on ? right - 16 : right - 44, middle, 12, White);
        } else {
            if (row.adjust) {
                canvas::Print(right, middle, 26, "+", selected ? Teal : Faint, Align::Right);
                valueLeft -= 34;
            }
            const std::string value = canvas::Ellipsize(row.value, 22, 380);
            canvas::Print(valueLeft, middle, 22, value, row.accent, Align::Right);
            valueLeft -= canvas::TextWidth(value, 22);
            if (row.level >= 0) {
                valueLeft = right - 34 - 80 - 140;
                canvas::RoundRect(valueLeft, middle - 4, 140, 8, 4, Faint);
                canvas::RoundRectGradient(valueLeft, middle - 4, std::max(8.0f, 140 * row.level), 8, 4, Teal, Blue);
            }
            if (row.adjust) {
                valueLeft -= 22;
                canvas::Print(valueLeft, middle, 26, "-", selected ? Teal : Faint, Align::Center);
                valueLeft -= 10;
            }
        }
        const float textWidth = valueLeft - area.x - 44;
        canvas::Print(area.x + 24, row.help.empty() ? middle : middle - 14, 24, canvas::Ellipsize(row.title, 24, textWidth), White);
        if (!row.help.empty())
            canvas::Print(area.x + 24, middle + 17, 19, canvas::Ellipsize(row.help, 19, textWidth), Dim);
    }
    if (total > area.height) {
        const float thumb = std::max(40.0f, area.height * area.height / total);
        canvas::ResetClip();
        canvas::RoundRect(area.x + area.width + 8, area.y + (area.height - thumb) * m_scroll / (total - area.height), 4, thumb, 2, Faint);
    }
}

std::vector<Hint> ListPage::Hints() const {
    std::vector<Hint> hints;
    if (m_selected >= 0 && m_selected < static_cast<int>(m_rows.size())) {
        const Row &row = m_rows[m_selected];
        if (row.adjust)
            hints.push_back({"< >", Text::HintChange});
        if (row.IsSelectable() && row.activate)
            hints.push_back({"A", row.kind == Row::Kind::Toggle ? Text::HintChange : Text::HintSelect});
    }
    hints.push_back({"B", Text::HintBack});
    return hints;
}
