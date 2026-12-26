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
#pragma once
#include <stratosphere.hpp>

namespace ams::mitm {

    /* Diagnostic log, recreated on every boot. Messages are written by the async worker thread, so callers never wait for the SD card.
       Messages are dropped when the work queue or the file is full. */
    constexpr const char LogFilePath[] = "sdmc:/config/MissionControl/log.txt";

    void InitializeLog();
    void Log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
    void LogBytes(u16 vid, u16 pid, size_t report_size, const u8 *data, size_t size);

}
