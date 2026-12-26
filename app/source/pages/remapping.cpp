#include "../core/files.hpp"
#include "../core/paths.hpp"
#include "../core/remap.hpp"
#include "pages.hpp"

using namespace theme;

namespace {

std::string ReadLog() {
    std::string log;
    files::Read(paths::UsbLog, &log);
    return log;
}

class RemapPage : public ListPage {
public:
    explicit RemapPage(const remap::Pad &pad) : m_pad(pad), m_log(ReadLog()) {
        Ini ini;
        ini.Load(paths::UsbConfig);
        m_saved = m_mapping = remap::Load(ini, pad.id, m_log);
    }

    std::string Title() const override { return m_pad.name.empty() ? m_pad.id : m_pad.name; }

    bool CanClose() override {
        if (m_mapping.current == m_saved.current)
            return true;
        app::Ask(Tr(Text::RemapDiscard), Text::Yes, [this] {
            m_mapping = m_saved;
            app::Close();
        }, true);
        return false;
    }

private:
    double RefreshInterval() const override { return 1e9; }

    std::string FunctionName(int function) const { return function == remap::None ? Tr(Text::RemapCustom) : remap::Functions[function].label; }

    void Choose(int button) {
        std::vector<std::string> labels;
        for (const remap::Function &function : remap::Functions)
            labels.push_back(function.label);
        const int current = m_mapping.FunctionOf(button);
        app::Pick(Trf(Text::RemapChoose, remap::Functions[button].label), labels, current == remap::None ? button : current, [this, button](int function) {
            m_mapping.Assign(button, function);
            Refresh();
        });
    }

    void Save() {
        if (!remap::Save(m_pad.id, m_mapping, m_log))
            return app::Toast(Tr(Text::SdError), app::Tone::Bad);
        m_saved = m_mapping;
        app::Close();
        app::Toast(Tr(Text::RemapSaved), app::Tone::Good);
    }

    std::vector<Row> Build() override {
        std::vector<Row> rows;
        if (m_mapping.current != m_saved.current)
            rows.push_back({.title = Tr(Text::RemapSave), .accent = Teal, .activate = [this] { Save(); }});
        rows.push_back({.kind = Row::Kind::Header, .title = std::string(Tr(Text::RemapSwap)) + "  -  " + m_pad.id});
        bool any = false;
        for (int i = 0; i < remap::Count; i++) {
            if (!m_mapping.HasButton(i))
                continue;
            any = true;
            const int function = m_mapping.FunctionOf(i);
            rows.push_back({.kind = Row::Kind::Value, .title = Trf(Text::RemapButton, remap::Functions[i].label), .value = FunctionName(function),
                            .accent = function == i ? Dim : Teal, .activate = [this, i] { Choose(i); }});
        }
        if (!any)
            rows.push_back({.kind = Row::Kind::Note, .title = Tr(Text::RemapNoButtons), .accent = Amber});
        else if (m_mapping.IsChanged())
            rows.push_back({.title = Tr(Text::RemapReset), .activate = [this] { m_mapping.current = m_mapping.original; }});
        return rows;
    }

    remap::Pad m_pad;
    std::string m_log;
    remap::Mapping m_mapping, m_saved;
};

class PadListPage : public ListPage {
    std::string Title() const override { return Tr(Text::RemapPick); }
    double RefreshInterval() const override { return 1e9; }

    void Enter() override {
        Ini ini;
        ini.Load(paths::UsbConfig);
        m_pads = remap::ListPads(ini, ReadLog());
        ListPage::Enter();
    }

    std::vector<Row> Build() override {
        std::vector<Row> rows;
        int hidden = 0;
        for (const remap::Pad &pad : m_pads) {
            if (!pad.seen && !pad.remapped && !m_showAll) {
                hidden++;
                continue;
            }
            rows.push_back({.title = pad.name.empty() ? pad.id : pad.name, .help = pad.id + (pad.seen ? std::string("  -  ") + Tr(Text::RemapSeen) : ""),
                            .value = pad.remapped ? Tr(Text::RemapRemapped) : "", .accent = Teal, .activate = [pad] { app::Open(std::make_unique<RemapPage>(pad)); }});
        }
        if (rows.empty())
            rows.push_back({.kind = Row::Kind::Note, .title = Tr(Text::RemapNoPads), .accent = Teal});
        if (hidden > 0)
            rows.push_back({.title = Trf(Text::RemapShowAll, hidden), .activate = [this] { m_showAll = true; }});
        return rows;
    }

    std::vector<remap::Pad> m_pads;
    bool m_showAll = false;
};

} // namespace

std::unique_ptr<Page> pages::RemapPads() { return std::make_unique<PadListPage>(); }
