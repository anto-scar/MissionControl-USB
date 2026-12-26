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
#include "emulated_switch_controller.hpp"
#include <atomic>

namespace ams::controller {

    /* Handler for controllers that are not in any of the hardware id lists.
       On connection the pad is asked to identify itself with the Switch protocol. If it answers it is treated like a Pro Controller,
       otherwise it is emulated and its raw reports are logged so that support can be added. */
    class UnknownController final : public EmulatedSwitchController {
        public:
            UnknownController(bluetooth::Address address, HardwareID id)
            : EmulatedSwitchController(address, id), m_switch_compatible(false), m_logged_reports(0), m_last_report() { }

            virtual Result Initialize() override;
            virtual Result HandleOutputDataReport(const u8 *report_buffer, size_t size) override;

        protected:
            virtual void ParseInputReport(const u8 *report_buffer, size_t size) override;
            virtual size_t FillInputReport(u8 *report_buffer, size_t size) override;

        private:
            static constexpr int ProbeAttempts = 2;
            static constexpr u32 MaxLoggedReports = 64;
            static constexpr size_t LoggedReportSize = 20;

            bool ProbeSwitchProtocol();
            void LogInputReport(const u8 *report_buffer, size_t size);

        private:
            std::atomic<bool> m_switch_compatible;
            u32 m_logged_reports;
            os::Tick m_last_log_tick;
            std::array<u8, LoggedReportSize> m_last_report;
    };

}
