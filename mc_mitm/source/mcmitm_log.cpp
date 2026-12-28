/*
 * Copyright (c) 2020-2026 ndeadly
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#include "mcmitm_log.hpp"
#include "mcmitm_config.hpp"
#include "async/async.hpp"

namespace ams::mitm {

    namespace {

        constexpr s64 MaxLogSize = 64_KB;
        constexpr size_t MaxMessageSize = 160;
        constexpr size_t MaxLoggedBytes = 24;

        /* Only touched by the worker thread. */
        constinit s64 g_log_offset = 0;

        constinit bool g_log_started = false;

        Result AppendLine(const char *line) {
            const s64 size = std::strlen(line);
            R_SUCCEED_IF(g_log_offset + size > MaxLogSize);

            fs::FileHandle file;
            R_TRY(fs::OpenFile(std::addressof(file), LogFilePath, fs::OpenMode_Write | fs::OpenMode_AllowAppend));
            ON_SCOPE_EXIT { fs::CloseFile(file); };

            R_TRY(fs::WriteFile(file, g_log_offset, line, size, fs::WriteOption::Flush));
            g_log_offset += size;

            R_SUCCEED();
        }

    }

    void InitializeLog() {
        if (g_log_started || !GetGlobalConfig()->general.enable_logging) {
            return;
        }
        g_log_started = true;

        async::TryQueueWork([]() -> Result {
            R_TRY(fs::EnsureDirectory("sdmc:/config/MissionControl"));
            R_DISCARD(fs::DeleteFile(LogFilePath));
            R_RETURN(fs::CreateFile(LogFilePath, 0));
        });

        const u32 version = hos::GetVersion();
        Log("Mission Control log, firmware %u.%u.%u", (version >> 24) & 0xFF, (version >> 16) & 0xFF, (version >> 8) & 0xFF);
    }

    void Log(const char *fmt, ...) {
        if (!GetGlobalConfig()->general.enable_logging) {
            return;
        }

        std::array<char, MaxMessageSize> message;
        std::va_list vl;
        va_start(vl, fmt);
        util::VSNPrintf(message.data(), message.size(), fmt, vl);
        va_end(vl);

        const s64 seconds = os::GetSystemTick().ToTimeSpan().GetSeconds();
        async::TryQueueWork([message, seconds]() -> Result {
            char line[MaxMessageSize + 0x20];
            util::SNPrintf(line, sizeof(line), "%5lds  %s\n", static_cast<long>(seconds), message.data());
            R_RETURN(AppendLine(line));
        });
    }

    void LogBytes(u16 vid, u16 pid, size_t report_size, const u8 *data, size_t size) {
        if (!GetGlobalConfig()->general.enable_logging) {
            return;
        }

        std::array<u8, MaxLoggedBytes> bytes = {};
        size = std::min(size, bytes.size());
        std::memcpy(bytes.data(), data, size);

        async::TryQueueWork([=]() -> Result {
            char line[0x20 + 3 * MaxLoggedBytes + 2];
            int length = util::SNPrintf(line, sizeof(line), "[%04x:%04x] %3zu bytes:", vid, pid, report_size);
            for (size_t i = 0; i < size; ++i) {
                length += util::SNPrintf(line + length, sizeof(line) - length, " %02x", bytes[i]);
            }
            util::SNPrintf(line + length, sizeof(line) - length, "\n");
            R_RETURN(AppendLine(line));
        });
    }

}
