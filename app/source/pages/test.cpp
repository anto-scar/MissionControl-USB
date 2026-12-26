// Live view of a controller: buttons, sticks, drift, motion, rumble and battery.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

#include "pages.hpp"

using namespace theme;
using namespace platform;

namespace {

// Tells drift from play: only a stick that has stayed still near the centre for a while is measured
class DriftMeter {
public:
    void Add(float x, float y) {
        m_x[m_next] = x;
        m_y[m_next] = y;
        m_next = (m_next + 1) % Samples;
        m_count = std::min(m_count + 1, Samples);
        if (m_count < Samples)
            return;
        const auto [minX, maxX] = std::minmax_element(m_x, m_x + Samples);
        const auto [minY, maxY] = std::minmax_element(m_y, m_y + Samples);
        const float distance = std::hypot((*minX + *maxX) / 2, (*minY + *maxY) / 2);
        if (*maxX - *minX < 0.03f && *maxY - *minY < 0.03f && distance < 0.3f)
            m_percent = static_cast<int>(std::lround(distance * 100));
    }
    int Percent() const { return m_percent; } // -1 until measured

private:
    static constexpr int Samples = 60;
    float m_x[Samples] = {}, m_y[Samples] = {};
    int m_next = 0, m_count = 0, m_percent = -1;
};

class TestPage : public Page {
    std::string Title() const override { return Tr(Text::Test); }
    bool TakesAllButtons() const override { return true; }
    std::vector<Hint> Hints() const override { return {{"+ -", Text::HintBack}}; }

    void Leave() override {
        StopRumble();
        StopSensors();
    }

    void Update(const Input &, bool focused) override {
        m_pads = Pads();
        const Pad *current = Find(m_slot);
        for (const Pad &pad : m_pads) {
            State &state = m_states[pad.slot];
            const uint32_t pressed = pad.buttons & ~state.previous;
            state.previous = pad.buttons;
            if (!focused)
                continue;
            state.seen |= pad.buttons;
            // The view follows whichever controller is being used
            if (pressed && pad.slot != m_slot) {
                StopRumble();
                m_slot = pad.slot;
                current = &pad;
            }
        }
        if (!current && !m_pads.empty()) {
            current = &m_pads.front();
            m_slot = current->slot;
        }
        if (!current)
            return;
        State &state = m_states[m_slot];
        state.left.Add(current->leftX, current->leftY);
        state.right.Add(current->rightX, current->rightY);
        m_motion = ReadMotion(m_slot);
        if (!focused)
            return;

        const bool both = (current->buttons & L3) && (current->buttons & R3);
        if (both && !m_rumbling)
            Rumble(m_slot, m_rumbling = true);
        else if (!both && m_rumbling)
            StopRumble();

        for (const Pad &pad : m_pads)
            if ((pad.buttons & Plus) && (pad.buttons & Minus))
                m_exit = true;
        // Wait for the release, or the same buttons would act on the menu
        const bool released = std::none_of(m_pads.begin(), m_pads.end(), [](const Pad &pad) { return pad.buttons & (Plus | Minus); });
        if (m_exit && released) {
            m_exit = false;
            StopRumble();
            app::FocusSidebar();
        }
    }

    void Tap(int, int y) override {
        if (y > 150 || m_pads.empty())
            return;
        auto next = std::find_if(m_pads.begin(), m_pads.end(), [this](const Pad &pad) { return pad.slot > m_slot; });
        StopRumble();
        m_slot = next == m_pads.end() ? m_pads.front().slot : next->slot;
    }

    void StopRumble() {
        if (m_rumbling)
            Rumble(m_slot, m_rumbling = false);
    }

    const Pad *Find(int slot) const {
        const auto found = std::find_if(m_pads.begin(), m_pads.end(), [slot](const Pad &pad) { return pad.slot == slot; });
        return found == m_pads.end() ? nullptr : &*found;
    }

    static void DrawKey(float x, float y, float width, float height, const std::string &label, uint32_t button, const Pad &pad, uint32_t seen) {
        const bool pressed = pad.buttons & button, tested = seen & button;
        const float radius = std::min(width, height) / 2;
        if (pressed)
            canvas::RoundRectGradient(x - width / 2, y - height / 2, width, height, radius, Teal, Blue);
        else
            canvas::RoundRect(x - width / 2, y - height / 2, width, height, radius, tested ? Rgb(0x25564F) : CardActive);
        if (tested && !pressed)
            canvas::RoundFrame(x - width / 2, y - height / 2, width, height, radius, 2, Teal);
        canvas::Print(x, y, 20, label, pressed || tested ? White : Dim, Align::Center);
    }

    static void DrawStick(float x, float y, float px, float py, uint32_t click, const Pad &pad, uint32_t seen, Text name, int drift) {
        constexpr float Radius = 78;
        canvas::Circle(x, y, Radius, Background);
        canvas::Ring(x, y, Radius, 3, pad.buttons & click ? Blue : seen & click ? Teal : Line);
        canvas::Rect(x - Radius + 10, y, Radius * 2 - 20, 1, Line);
        canvas::Rect(x, y - Radius + 10, 1, Radius * 2 - 20, Line);
        canvas::Circle(x + px * (Radius - 16), y - py * (Radius - 16), 14, pad.buttons & click ? Blue : Teal);
        char values[32];
        std::snprintf(values, sizeof(values), "%+d  %+d", static_cast<int>(std::lround(px * 100)), static_cast<int>(std::lround(py * 100)));
        canvas::Print(x, y + Radius + 22, 20, std::string(Tr(name)) + "   " + values, White, Align::Center);
        const bool measured = drift >= 0;
        const Text result = !measured ? Text::DriftMeasuring : drift < 5 ? Text::DriftNone : drift < 12 ? Text::DriftSome : Text::DriftHigh;
        canvas::Print(x, y + Radius + 48, 18, measured ? Trf(result, drift) : Tr(result), !measured ? Dim : drift < 5 ? Green : drift < 12 ? Amber : Red, Align::Center);
    }

    void DrawMotion(float x, float y, float width) const {
        canvas::Print(x, y, 20, Tr(Text::Motion), White, Align::Center);
        if (!m_motion.valid) {
            canvas::Print(x, y + 60, 18, Tr(Text::MotionNone), Dim, Align::Center);
            return;
        }
        static constexpr const char *Axes[] = {"X", "Y", "Z"};
        for (int i = 0; i < 6; i++) {
            const float rowY = y + 28 + i * 21, center = x + 16, half = width / 2 - 34;
            const float value = std::clamp(i < 3 ? m_motion.accel[i] / 2 : m_motion.gyro[i - 3] / 2, -1.0f, 1.0f);
            canvas::Print(x - width / 2, rowY, 16, std::string(i < 3 ? "acc " : "gyr ") + Axes[i % 3], Dim);
            canvas::RoundRect(center - half + 8, rowY - 3, half * 2 - 16, 6, 3, CardActive);
            const float reach = value * (half - 8);
            canvas::RoundRect(center + std::min(0.0f, reach) - 2, rowY - 3, std::fabs(reach) + 4, 6, 3, i < 3 ? Teal : Blue);
        }
    }

    void Draw(const Area &area, bool) override {
        const Pad *pad = Find(m_slot);
        if (!pad) {
            canvas::Print(area.x + area.width / 2.0f, area.y + area.height / 2.0f, 26, Tr(Text::NoControllers), Dim, Align::Center);
            canvas::Print(area.x + area.width / 2.0f, area.y + area.height / 2.0f + 40, 20, Tr(Text::TestExit), Faint, Align::Center);
            return;
        }
        const State &state = m_states[m_slot];
        canvas::RoundRect(area.x, area.y, area.width, 60, 14, Card);
        canvas::Print(area.x + 24, area.y + 30, 23, pages::SlotName(pad->slot) + "  -  " + pages::KindName(pad->kind) + "  -  " + pages::LinkName(pad->link), White);
        canvas::Print(area.x + area.width - 24, area.y + 30, 20, pages::BatteryText(*pad), Dim, Align::Right);

        const float top = area.y + 72, left = area.x, width = area.width;
        canvas::RoundRect(left, top, width, 416, 14, Card);
        const auto key = [&](float x, float y, float w, float h, const char *label, uint32_t button) {
            DrawKey(left + x, top + y, w, h, label, button, *pad, state.seen);
        };
        key(100, 38, 110, 40, "ZL", ZL);
        key(222, 38, 110, 40, "L", L);
        key(width - 222, 38, 110, 40, "R", R);
        key(width - 100, 38, 110, 40, "ZR", ZR);
        key(width / 2 - 40, 38, 48, 48, "-", Minus);
        key(width / 2 + 40, 38, 48, 48, "+", Plus);
        if (pad->kind == PadKind::JoyConLeft || pad->kind == PadKind::JoyConRight) {
            key(width / 2 - 45, 96, 76, 36, "SL", SL);
            key(width / 2 + 45, 96, 76, 36, "SR", SR);
        }
        const auto arrow = [&](float x, float y, float dx, float dy, uint32_t button) {
            key(x, y, 52, 52, "", button);
            const Color color = (pad->buttons | state.seen) & button ? White : Dim;
            const float cx = left + x, cy = top + y;
            canvas::Line(cx + dx * 8, cy + dy * 8, cx - dx * 5 + dy * 9, cy - dy * 5 + dx * 9, 3, color);
            canvas::Line(cx + dx * 8, cy + dy * 8, cx - dx * 5 - dy * 9, cy - dy * 5 - dx * 9, 3, color);
        };
        arrow(160, 104, 0, -1, Up);
        arrow(160, 204, 0, 1, Down);
        arrow(110, 154, -1, 0, Left);
        arrow(210, 154, 1, 0, Right);
        key(width - 160, 104, 52, 52, "X", X);
        key(width - 160, 204, 52, 52, "B", B);
        key(width - 210, 154, 52, 52, "Y", Y);
        key(width - 110, 154, 52, 52, "A", A);
        DrawStick(left + width / 2 - 118, top + 236, pad->leftX, pad->leftY, L3, *pad, state.seen, Text::LeftStick, state.left.Percent());
        DrawStick(left + width / 2 + 118, top + 236, pad->rightX, pad->rightY, R3, *pad, state.seen, Text::RightStick, state.right.Percent());
        DrawMotion(left + 140, top + 258, 230);
        canvas::Print(left + width - 140, top + 262, 20, Tr(Text::Rumble), White, Align::Center);
        canvas::Circle(left + width - 140, top + 326, 30, m_rumbling ? Blue : CardActive);
        for (int i = 0; i < 2; i++) {
            const float offset = 40 + i * 12.0f, half = 14 + i * 6.0f;
            for (const float side : {-1.0f, 1.0f})
                canvas::Line(left + width - 140 + side * offset, top + 326 - half, left + width - 140 + side * offset, top + 326 + half, 4, m_rumbling ? Teal : CardActive);
        }

        const float hints = area.y + 72 + 416 + 28;
        canvas::Print(area.x + 6, hints, 19, Tr(Text::TestHelp), White);
        canvas::Print(area.x + 6, hints + 28, 19, Tr(Text::TestSwitch), Dim);
        canvas::Print(area.x + area.width - 6, hints, 19, Tr(Text::TestExit), Teal, Align::Right);
        canvas::Print(area.x + area.width - 6, hints + 28, 19, Tr(Text::TestRumble), Dim, Align::Right);
    }

    struct State {
        uint32_t seen = 0, previous = ~0u;
        DriftMeter left, right;
    };
    std::vector<Pad> m_pads;
    std::map<int, State> m_states;
    Motion m_motion;
    int m_slot = -1;
    bool m_rumbling = false, m_exit = false;
};

} // namespace

std::unique_ptr<Page> pages::ControllerTest() { return std::make_unique<TestPage>(); }
