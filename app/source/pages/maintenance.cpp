// Logs, report, backups and updates.
#include <algorithm>
#include <cstdio>

#include "../core/backup.hpp"
#include "../core/files.hpp"
#include "../core/ini.hpp"
#include "../core/paths.hpp"
#include "../core/report.hpp"
#include "../core/update.hpp"
#include "pages.hpp"

using namespace theme;

namespace {

// ---------------------------------------------------------------- logs

class LogPage : public Page {
public:
    LogPage(Text title, const std::string &text) : m_title(title) {
        for (const std::string &line : SplitLines(text)) {
            std::string clean;
            for (const char c : line)
                clean += static_cast<unsigned char>(c) < 0x20 ? ' ' : c;
            for (const std::string &part : canvas::Wrap(clean, FontSize, 880))
                m_lines.push_back(part);
        }
        m_scroll = 1e9f; // The end is where the news is
    }

private:
    static constexpr float FontSize = 18, LineHeight = 25;

    std::string Title() const override { return Tr(m_title); }
    std::vector<Hint> Hints() const override { return {{"L", Text::HintPage}, {"R", Text::HintPage}, {"B", Text::HintBack}}; }

    void Update(const platform::Input &input, bool) override {
        if (input.held & platform::Up)
            m_scroll -= 12;
        if (input.held & platform::Down)
            m_scroll += 12;
        if (input.down & platform::L)
            m_scroll -= 500;
        if (input.down & platform::R)
            m_scroll += 500;
    }
    void Drag(int delta) override { m_scroll -= delta; }

    void Draw(const Area &area, bool) override {
        const float total = m_lines.size() * LineHeight + 24;
        m_scroll = std::clamp(m_scroll, 0.0f, std::max(0.0f, total - area.height));
        canvas::RoundRect(area.x, area.y, area.width, area.height, 14, Card);
        canvas::SetClip(area.x, area.y + 8, area.width, area.height - 16);
        const int first = std::max(0, static_cast<int>((m_scroll - 12) / LineHeight));
        const int last = std::min(static_cast<int>(m_lines.size()), first + static_cast<int>(area.height / LineHeight) + 2);
        for (int i = first; i < last; i++)
            canvas::Print(area.x + 24, area.y + 24 + i * LineHeight - m_scroll, FontSize, m_lines[i], Rgb(0xCBD5E4));
        canvas::ResetClip();
        if (total > area.height) {
            const float thumb = std::max(40.0f, area.height * area.height / total);
            canvas::RoundRect(area.x + area.width + 8, area.y + (area.height - thumb) * m_scroll / (total - area.height), 4, thumb, 2, Faint);
        }
    }

    Text m_title;
    std::vector<std::string> m_lines;
    float m_scroll = 0;
};

class LogsPage : public ListPage {
    std::string Title() const override { return Tr(Text::Logs); }

    static void OpenLog(Text title, const char *path) {
        std::string text;
        if (!files::Read(path, &text))
            return app::Toast(Tr(Text::LogMissing), app::Tone::Bad);
        constexpr size_t MaxShown = 128 * 1024;
        if (text.size() > MaxShown)
            text = text.substr(text.find('\n', text.size() - MaxShown) + 1);
        app::Open(std::make_unique<LogPage>(title, text));
    }

    std::vector<Row> Build() override {
        return {{.title = Tr(Text::ReadBluetoothLog), .help = paths::BluetoothLog, .activate = [] { OpenLog(Text::BluetoothLog, paths::BluetoothLog); }},
                {.title = Tr(Text::ReadUsbLog), .help = paths::UsbLog, .activate = [] { OpenLog(Text::UsbLog, paths::UsbLog); }},
                {.title = Tr(Text::ExportReport), .help = Tr(Text::ExportReportHelp), .activate = [] {
                     std::string path;
                     if (report::Export(&path))
                         app::Tell(std::string(Tr(Text::ReportSaved)) + "\n" + path);
                     else
                         app::Toast(Tr(Text::SdError), app::Tone::Bad);
                 }}};
    }
};

// ---------------------------------------------------------------- backups

class BackupsPage : public ListPage {
    std::string Title() const override { return Tr(Text::BackupsPage); }

    static void Manage(const std::string &name) {
        app::Pick(name, {Tr(Text::BackupRestore), Tr(Text::BackupDelete)}, 0, [name](int choice) {
            if (choice == 0) {
                app::Ask(Trf(Text::BackupRestoreAsk, name.c_str()), Text::BackupRestore, [name] {
                    const bool ok = backup::Restore(name);
                    LoadLanguage();
                    app::NeedsReboot();
                    app::Toast(Tr(ok ? Text::BackupRestored : Text::SdError), ok ? app::Tone::Good : app::Tone::Bad);
                });
            } else {
                app::Ask(Trf(Text::BackupDeleteAsk, name.c_str()), Text::BackupDelete, [name] {
                    const bool ok = backup::Delete(name);
                    app::Toast(Tr(ok ? Text::BackupDeleted : Text::SdError), ok ? app::Tone::Good : app::Tone::Bad);
                }, true);
            }
        });
    }

    std::vector<Row> Build() override {
        std::vector<Row> rows;
        rows.push_back({.title = Tr(Text::BackupCreate), .help = Tr(Text::BackupHelp), .activate = [] {
                            const bool ok = backup::Create(platform::Timestamp());
                            app::Toast(Tr(ok ? Text::BackupCreated : Text::SdError), ok ? app::Tone::Good : app::Tone::Bad);
                        }});
        rows.push_back({.kind = Row::Kind::Header, .title = Tr(Text::BackupSaved)});
        const auto names = backup::List();
        for (const std::string &name : names)
            rows.push_back({.title = name, .activate = [name] { Manage(name); }});
        if (names.empty())
            rows.push_back({.kind = Row::Kind::Note, .title = Tr(Text::BackupNone), .accent = Faint});
        return rows;
    }
};

// ---------------------------------------------------------------- updates

class UpdatesPage : public ListPage {
    std::string Title() const override { return Tr(Text::Updates); }

    static Text ErrorText(update::Error error) {
        switch (error) {
            case update::Error::BadReply: return Text::UpdateBadReply;
            case update::Error::NoPackage: return Text::UpdateNoPackage;
            case update::Error::BadChecksum:
            case update::Error::BadPackage: return Text::UpdateBadFile;
            default: return Text::UpdateSdError;
        }
    }

    static void Check() {
        std::string reply;
        bool cancelled = false;
        const auto idle = [&] { return !(cancelled = cancelled || !app::Progress(Tr(Text::Connecting), -1, true)); };
        app::Progress(Tr(Text::Connecting), -1, false);
        const bool ok = platform::Download(update::LatestReleaseUrl, [&](const char *data, size_t size) {
            reply.append(data, size);
            return reply.size() < 1024 * 1024;
        }, idle);
        if (!ok)
            return app::Tell(Tr(cancelled ? Text::UpdateCancelled : Text::UpdateNoNetwork));

        update::Release release;
        const update::Error error = update::ParseRelease(reply, &release);
        if (error == update::Error::BadReply)
            return app::Tell(Tr(Text::UpdateBadReply));
        if (Version::Parse(release.tag) <= Version::Parse(APP_VERSION))
            return app::Tell(Tr(Text::UpToDate));
        if (error != update::Error::None)
            return app::Tell(Tr(ErrorText(error)));
        app::Ask(Trf(Text::UpdateAsk, Version::Parse(release.tag).Text().c_str()), Text::Yes, [release] { Install(release); });
    }

    static bool Fetch(const update::Release &release, bool *cancelled, bool *sdError) {
        if (!files::MakeDirectories(paths::Update))
            return !(*sdError = true);
        FILE *file = fopen(files::Real(update::PackagePath()).c_str(), "wb");
        if (!file)
            return !(*sdError = true);
        uint64_t received = 0;
        bool ok = platform::Download(release.url, [&](const char *data, size_t size) {
            received += size;
            *sdError = fwrite(data, 1, size, file) != size;
            return !*sdError && received <= release.size;
        }, [&] {
            const float fraction = release.size ? static_cast<float>(received) / static_cast<float>(release.size) : -1.0f;
            return !(*cancelled = *cancelled || !app::Progress(Tr(Text::Downloading), fraction, true));
        });
        if (fclose(file) != 0)
            *sdError = true;
        return ok && !*sdError;
    }

    static void Install(const update::Release &release) {
        bool cancelled = false, sdError = false;
        platform::KeepAwake(true);
        if (!Fetch(release, &cancelled, &sdError)) {
            platform::KeepAwake(false);
            files::Remove(update::PackagePath());
            return app::Tell(Tr(cancelled ? Text::UpdateCancelled : sdError ? Text::SdError : Text::UpdateNoNetwork));
        }
        update::Error error = update::Verify(release);
        if (error == update::Error::None)
            error = update::Install([](int done, int total) {
                if (done % 8 == 0 || done == total)
                    app::Progress(Tr(Text::Installing), static_cast<float>(done) / static_cast<float>(total), false);
            });
        platform::KeepAwake(false);
        if (error != update::Error::None) {
            files::Remove(update::PackagePath());
            return app::Tell(Tr(ErrorText(error)));
        }
        app::NeedsReboot();
        app::Tell(Trf(Text::UpdateDone, Version::Parse(release.tag).Text().c_str()));
    }

    std::vector<Row> Build() override {
        return {{.kind = Row::Kind::Value, .title = Tr(Text::InstalledVersion), .value = APP_VERSION},
                {.title = Tr(Text::CheckUpdates), .help = Tr(Text::CheckUpdatesHelp), .activate = Check}};
    }
};

} // namespace

std::unique_ptr<Page> pages::Logs() { return std::make_unique<LogsPage>(); }
std::unique_ptr<Page> pages::Backups() { return std::make_unique<BackupsPage>(); }
std::unique_ptr<Page> pages::Updates() { return std::make_unique<UpdatesPage>(); }
