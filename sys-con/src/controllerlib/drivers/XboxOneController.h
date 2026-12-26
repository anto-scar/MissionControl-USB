#pragma once

#include <chrono>
#include "BaseController.h"

namespace controllerlib
{
    // References used:
    // https://github.com/quantus/xbox-one-controller-protocol
    // https://cs.chromium.org/chromium/src/device/gamepad/xbox_controller_mac.mm

    _PACKED(struct XboxOneButtonData {
        uint8_t type;
        uint8_t const_0;
        uint16_t id;

        bool button5 : 1; // sync
        bool dummy : 1;   // dummy - Always 0
        bool button6 : 1;
        bool button7 : 1;

        bool button1 : 1;
        bool button2 : 1;
        bool button3 : 1;
        bool button4 : 1;

        bool dpad_up : 1;
        bool dpad_down : 1;
        bool dpad_left : 1;
        bool dpad_right : 1;

        bool button8 : 1;
        bool button9 : 1;
        bool button10 : 1;
        bool button11 : 1;

        uint16_t trigger_left;
        uint16_t trigger_right;

        int16_t stick_left_x;
        int16_t stick_left_y;
        int16_t stick_right_x;
        int16_t stick_right_y;
    });

    class XboxOneController : public BaseController
    {
    private:
        RawInputData m_rawInput;
        uint8_t m_rumble_sequence = 0;

        // Silent pads: other start-up sequences are tried in turn until the first input arrives.
        bool m_input_received = false;
        uint8_t m_retry_count = 0;
        std::chrono::steady_clock::time_point m_next_retry{};
        void RetryInit();
        void OnInputReceived();

        Status SendInitBytes(uint16_t input_idx);
        Status SendInitPacket(uint16_t input_idx, const uint8_t *data, size_t length, uint8_t sequence);
        Status WriteAckModeReport(uint16_t input_idx, uint8_t sequence);

    public:
        // Decodes a GIP input report (command 0x20) into pins 1-11, the D-pad and the analog axes.
        static void DecodeInput(const XboxOneButtonData &report, RawInputData *rawData);

        XboxOneController(std::unique_ptr<IUSBDevice> &&device, const ControllerConfig &config, std::unique_ptr<ILogger> &&logger);
        virtual ~XboxOneController() override;

        virtual Status Initialize() override;

        virtual Status ReadNextBuffer(uint8_t *buffer, size_t *size, uint16_t *input_idx, uint32_t timeout_us) override;

        virtual Status ParseData(uint8_t *buffer, size_t size, RawInputData *rawData, uint16_t *input_idx) override;

        bool Support(ControllerFeature feature) const override { return feature == SUPPORTS_RUMBLE; }

        Status SetRumble(uint16_t input_idx, const RumbleValue &rumble) override;
    };
} // namespace controllerlib
