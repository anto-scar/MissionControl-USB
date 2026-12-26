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
#include "unknown_controller.hpp"
#include "../mcmitm_log.hpp"

namespace ams::controller {

    Result UnknownController::Initialize() {
        R_TRY(EmulatedSwitchController::Initialize());

        m_switch_compatible = this->ProbeSwitchProtocol();
        mitm::Log("[%04x:%04x] not in the supported list, Switch protocol: %s", m_id.vid, m_id.pid, m_switch_compatible ? "yes, handled as Pro Controller" : "no answer");

        R_SUCCEED();
    }

    bool UnknownController::ProbeSwitchProtocol() {
        SwitchHidCommandOutputReport request = {};
        request.report_id  = SwitchHidReportId::CommandOutputReport;
        request.command.id = SwitchHidCommandId::GetDeviceInfo;

        /* Neutral rumble data, so that the request can't make the motors move. */
        constexpr u8 NeutralRumble[] = { 0x00, 0x01, 0x40, 0x40, 0x00, 0x01, 0x40, 0x40 };
        static_assert(sizeof(NeutralRumble) == sizeof(request.motor_data));
        std::memcpy(&request.motor_data, NeutralRumble, sizeof(NeutralRumble));

        for (int i = 0; i < ProbeAttempts; ++i) {
            request.packet_number = i;

            bluetooth::HidReport response = {};
            if (R_FAILED(this->WriteDataReport(&request, sizeof(request), static_cast<u8>(SwitchHidReportId::CommandInputReport), &response))) {
                continue;
            }

            if (response.size < offsetof(SwitchHidCommandInputReport, command_response) + 2 * sizeof(SwitchHidCommandId)) {
                continue;
            }

            auto report = reinterpret_cast<const SwitchHidCommandInputReport *>(response.data);
            if ((report->command_response.response_id == SwitchHidCommandId::DeviceInfo) && (report->command_response.request_id == SwitchHidCommandId::GetDeviceInfo)) {
                return true;
            }
        }

        return false;
    }

    Result UnknownController::HandleOutputDataReport(const u8 *report_buffer, size_t size) {
        if (m_switch_compatible) {
            R_RETURN(SwitchController::HandleOutputDataReport(report_buffer, size));
        }

        R_RETURN(EmulatedSwitchController::HandleOutputDataReport(report_buffer, size));
    }

    void UnknownController::ParseInputReport(const u8 *report_buffer, size_t size) {
        if (!m_switch_compatible) {
            this->LogInputReport(report_buffer, size);
        }

        EmulatedSwitchController::ParseInputReport(report_buffer, size);
    }

    size_t UnknownController::FillInputReport(u8 *report_buffer, size_t size) {
        /* Returning 0 forwards the original report, as is done for official controllers. */
        return m_switch_compatible ? 0 : EmulatedSwitchController::FillInputReport(report_buffer, size);
    }

    void UnknownController::LogInputReport(const u8 *report_buffer, size_t size) {
        if (m_logged_reports >= MaxLoggedReports) {
            return;
        }

        std::array<u8, LoggedReportSize> report = {};
        std::memcpy(report.data(), report_buffer, std::min(size, report.size()));
        if ((m_logged_reports > 0) && (report == m_last_report)) {
            return;
        }

        const auto now = os::GetSystemTick();
        if ((m_logged_reports > 0) && ((now - m_last_log_tick).ToTimeSpan() < ams::TimeSpan::FromMilliSeconds(100))) {
            return;
        }

        m_last_report   = report;
        m_last_log_tick = now;
        ++m_logged_reports;

        mitm::LogBytes(m_id.vid, m_id.pid, size, report.data(), std::min(size, report.size()));
    }

}
