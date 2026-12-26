#include "drivers/XboxOneController.h"
#include <vector>

namespace controllerlib
{
// https://github.com/torvalds/linux/blob/master/drivers/input/joystick/xpad.c
#define GIP_CMD_ACK           0x01
#define GIP_CMD_ANNOUNCE      0x02
#define GIP_CMD_STATUS        0x03
#define GIP_CMD_IDENTIFY      0x04
#define GIP_CMD_POWER         0x05
#define GIP_CMD_AUTHENTICATE  0x06
#define GIP_CMD_VIRTUAL_KEY   0x07
#define GIP_CMD_AUDIO_CONTROL 0x08
#define GIP_CMD_RUMBLE        0x09
#define GIP_CMD_LED           0x0a
#define GIP_CMD_FIRMWARE      0x0c
#define GIP_CMD_INPUT         0x20

#define GIP_SEQ0 0x00

#define GIP_OPT_ACK      0x10
#define GIP_OPT_INTERNAL 0x20

#define GIP_PL_LEN(N) (N)

#define GIP_PWR_ON 0x00
#define GIP_LED_ON 0x01

#define GIP_MOTOR_R   (1 << 0)
#define GIP_MOTOR_L   (1 << 1)
#define GIP_MOTOR_RT  (1 << 2)
#define GIP_MOTOR_LT  (1 << 3)
#define GIP_MOTOR_ALL (GIP_MOTOR_R | GIP_MOTOR_L | GIP_MOTOR_RT | GIP_MOTOR_LT)

// A vibration level is a percentage, not a byte: anything above 100 is out of protocol.
#define GIP_MOTOR_LEVEL_MAX 100

    /*
    How to find correct init sequence ?
        1. Use wireshark to capture the USB traffic
        2. Apply filter: "usb.src == host and usb.endpoint_address == 1" to filter the USB traffic
        3. Find to correct sequence
    */

    /*
        "Sequences" seems important for some controllers (Like PDP)
        Linux controller hardcode the sequence to 0, however some controller like the PDP (0e6f:02de and 0e6f:0316) need to have an incremental sequence during init.
    */

    static const uint8_t xboxone_hori_pdp_ack_id_3a[] = {
        GIP_CMD_ACK, GIP_OPT_INTERNAL, GIP_SEQ0, GIP_PL_LEN(9),
        0x00, GIP_CMD_IDENTIFY, GIP_OPT_INTERNAL, 0x3a, 0x00, 0x00, 0x00, 0x80, 0x00};

    static const uint8_t xboxone_identify[] = {
        GIP_CMD_IDENTIFY, GIP_OPT_INTERNAL, GIP_SEQ0, 0x00};

    static const uint8_t xboxone_pdp_ack_id_22[] = {
        GIP_CMD_ACK, GIP_OPT_INTERNAL, GIP_SEQ0, GIP_PL_LEN(9),
        0x00, GIP_CMD_IDENTIFY, GIP_OPT_INTERNAL, 0x22, 0x01, 0x00, 0x00, 0x12, 0x00};

    static const uint8_t xboxone_power_on[] = {
        GIP_CMD_POWER, GIP_OPT_INTERNAL, GIP_SEQ0, GIP_PL_LEN(1), GIP_PWR_ON};

    static const uint8_t xboxone_s_init[] = {
        GIP_CMD_POWER, GIP_OPT_INTERNAL, GIP_SEQ0, 0x0f, 0x06};

    static const uint8_t extra_input_packet_init[] = {
        0x4d, 0x10, GIP_SEQ0, 0x02, 0x07, 0x00};

    static const uint8_t xboxone_pdp_led_on[] = {
        GIP_CMD_LED, GIP_OPT_INTERNAL, GIP_SEQ0, GIP_PL_LEN(3), 0x00, GIP_LED_ON, 0x14};

    static const uint8_t xboxone_pdp_auth0[] = {// This one is need for 0e6f:02de and 0e6f:0316 and maybe some others ?
                                                GIP_CMD_AUTHENTICATE, 0xa0, GIP_SEQ0, 0x00, 0x92, 0x02};

    static const uint8_t xboxone_pdp_auth[] = {
        GIP_CMD_AUTHENTICATE, GIP_OPT_INTERNAL, GIP_SEQ0, GIP_PL_LEN(2), 0x01, 0x00};

    // Seq on rumble can be reset to 1
    static const uint8_t xboxone_rumblebegin_init[] = {
        GIP_CMD_RUMBLE, 0x00, GIP_SEQ0, GIP_PL_LEN(9),
        0x00, GIP_MOTOR_ALL, 0x00, 0x00, 0x1D, 0x1D, 0xFF, 0x00, 0x00};

    static const uint8_t xboxone_rumbleend_init[] = {
        GIP_CMD_RUMBLE, 0x00, GIP_SEQ0, GIP_PL_LEN(9),
        0x00, GIP_MOTOR_ALL, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    struct xboxone_init_packet
    {
        uint16_t idVendor;
        uint16_t idProduct;
        const uint8_t *data;
        int16_t len;
    };

#define XBOXONE_INIT_PKT(_vid, _pid, _data) \
    {                                       \
        .idVendor = (_vid),                 \
        .idProduct = (_pid),                \
        .data = (_data),                    \
        .len = sizeof(_data),               \
    }

    static const struct xboxone_init_packet xboxone_init_packets[] = {
        XBOXONE_INIT_PKT(0x0e6f, 0x02ea, xboxone_identify),      // sys-con add: 0e6f-02ea
        XBOXONE_INIT_PKT(0x0e6f, 0x02ea, xboxone_pdp_ack_id_22), // sys-con add: 0e6f-02ea
        XBOXONE_INIT_PKT(0x0e6f, 0x0165, xboxone_hori_pdp_ack_id_3a),
        XBOXONE_INIT_PKT(0x0f0d, 0x0067, xboxone_hori_pdp_ack_id_3a),
        XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_power_on),
        XBOXONE_INIT_PKT(0x045e, 0x02ea, xboxone_s_init),
        XBOXONE_INIT_PKT(0x045e, 0x0b00, xboxone_s_init),
        XBOXONE_INIT_PKT(0x045e, 0x0b00, extra_input_packet_init),
        XBOXONE_INIT_PKT(0x0e6f, 0x0000, xboxone_pdp_led_on),
        XBOXONE_INIT_PKT(0x0f0d, 0x01b2, xboxone_pdp_led_on),
        XBOXONE_INIT_PKT(0x20d6, 0xa01a, xboxone_pdp_led_on),
        XBOXONE_INIT_PKT(0x10f5, 0x7114, xboxone_pdp_led_on),
        XBOXONE_INIT_PKT(0x0e6f, 0x0000, xboxone_pdp_auth0), // sys-con add: 0e6f-02de and 0e6f-0316
        XBOXONE_INIT_PKT(0x0e6f, 0x0000, xboxone_pdp_auth),
        XBOXONE_INIT_PKT(0x0f0d, 0x01b2, xboxone_pdp_auth),
        XBOXONE_INIT_PKT(0x20d6, 0xa01a, xboxone_pdp_auth),
        XBOXONE_INIT_PKT(0x10f5, 0x7114, xboxone_pdp_auth),
        XBOXONE_INIT_PKT(0x2dc8, 0x0000, xboxone_pdp_auth), // sys-con add: 2dc8-2008
        XBOXONE_INIT_PKT(0x24c6, 0x541a, xboxone_rumblebegin_init),
        XBOXONE_INIT_PKT(0x24c6, 0x542a, xboxone_rumblebegin_init),
        XBOXONE_INIT_PKT(0x24c6, 0x543a, xboxone_rumblebegin_init),
        XBOXONE_INIT_PKT(0x24c6, 0x541a, xboxone_rumbleend_init),
        XBOXONE_INIT_PKT(0x24c6, 0x542a, xboxone_rumbleend_init),
        XBOXONE_INIT_PKT(0x24c6, 0x543a, xboxone_rumbleend_init),
    };

    // An unused slot ends a sequence.
    static const struct xboxone_init_packet xboxone_retry_sequences[][4] = {
        {
            // What the Linux driver sends to PDP pads (0e6f): no GIP_CMD_AUTHENTICATE 0x92 request
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_power_on),
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_pdp_led_on),
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_pdp_auth),
        },
        {
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_identify),
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_power_on),
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_pdp_auth),
        },
        {
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_power_on),
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_s_init),
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_pdp_led_on),
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_pdp_auth),
        },
        {
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_power_on),
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_pdp_led_on),
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_pdp_auth0),
            XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_pdp_auth),
        },
    };

    static constexpr auto RetryInterval = std::chrono::seconds(3);
    static constexpr uint8_t MaxRetries = 16;

    XboxOneController::XboxOneController(std::unique_ptr<IUSBDevice> &&device, const ControllerConfig &config, std::unique_ptr<ILogger> &&logger)
        : BaseController(std::move(device), config, std::move(logger))
    {
    }

    XboxOneController::~XboxOneController()
    {
    }

    Status XboxOneController::Initialize()
    {
        Status result = BaseController::Initialize();
        if (result != Status::Success)
            return result;

        m_next_retry = std::chrono::steady_clock::now() + RetryInterval;
        return SendInitBytes(0);
    }

    void XboxOneController::OnInputReceived()
    {
        if (m_input_received)
            return;

        m_input_received = true;
        m_logger->Log(LogLevel::Info, "XboxOneController[%04x-%04x] First input received after %d retries", m_device->GetVendor(), m_device->GetProduct(), m_retry_count);
    }

    void XboxOneController::RetryInit()
    {
        if (m_outPipe.empty() || m_inPipe.empty())
            return;

        const size_t index = m_retry_count % (sizeof(xboxone_retry_sequences) / sizeof(xboxone_retry_sequences[0]));
        m_retry_count++;
        m_logger->Log(LogLevel::Info, "XboxOneController[%04x-%04x] No input yet, trying start-up sequence %d (retry %d)", m_device->GetVendor(), m_device->GetProduct(), (int)index + 1, m_retry_count);

        uint8_t packet_seq = 1;
        for (const xboxone_init_packet &packet : xboxone_retry_sequences[index])
        {
            if (packet.data == nullptr || m_input_received)
                break;
            if (SendInitPacket(0, packet.data, packet.len, packet_seq++) != Status::Success)
                break;
        }
    }

    Status XboxOneController::ReadNextBuffer(uint8_t *buffer, size_t *size, uint16_t *input_idx, uint32_t timeout_us)
    {
        if (!m_input_received && m_retry_count < MaxRetries && std::chrono::steady_clock::now() >= m_next_retry)
        {
            RetryInit();
            m_next_retry = std::chrono::steady_clock::now() + RetryInterval;
        }

        return BaseController::ReadNextBuffer(buffer, size, input_idx, timeout_us);
    }

    void XboxOneController::DecodeInput(const XboxOneButtonData &report, RawInputData *rawData)
    {
        rawData->buttons[1] = report.button1;
        rawData->buttons[2] = report.button2;
        rawData->buttons[3] = report.button3;
        rawData->buttons[4] = report.button4;
        rawData->buttons[5] = report.button5;
        rawData->buttons[6] = report.button6;
        rawData->buttons[7] = report.button7;
        rawData->buttons[8] = report.button8;
        rawData->buttons[9] = report.button9;
        rawData->buttons[10] = report.button10;
        rawData->buttons[11] = report.button11;

        rawData->analog[AnalogAxis::Rx] = BaseController::Normalize(report.trigger_left, 0, 1023);
        rawData->analog[AnalogAxis::Ry] = BaseController::Normalize(report.trigger_right, 0, 1023);

        rawData->analog[AnalogAxis::X] = BaseController::Normalize(report.stick_left_x, -32768, 32767);
        rawData->analog[AnalogAxis::Y] = BaseController::Normalize(-report.stick_left_y, -32768, 32767);
        rawData->analog[AnalogAxis::Z] = BaseController::Normalize(report.stick_right_x, -32768, 32767);
        rawData->analog[AnalogAxis::Rz] = BaseController::Normalize(-report.stick_right_y, -32768, 32767);

        rawData->buttons[DPAD_UP_BUTTON_ID] = report.dpad_up;
        rawData->buttons[DPAD_RIGHT_BUTTON_ID] = report.dpad_right;
        rawData->buttons[DPAD_DOWN_BUTTON_ID] = report.dpad_down;
        rawData->buttons[DPAD_LEFT_BUTTON_ID] = report.dpad_left;
    }

    Status XboxOneController::ParseData(uint8_t *buffer, size_t size, RawInputData *rawData, uint16_t *input_idx)
    {
        (void)input_idx;

        // buttonData->type is the first byte of the report; it must be present before we read it.
        if (size < sizeof(XboxOneButtonData::type))
            return Status::UnexpectedData;

        XboxOneButtonData *buttonData = reinterpret_cast<XboxOneButtonData *>(buffer);

        if (buttonData->type == GIP_CMD_INPUT) // Button data
        {
            if (size < sizeof(XboxOneButtonData))
            {
                m_logger->Log(LogLevel::Error, "XboxOneController[%04x-%04x] Unexpected data size (%d < %d)", m_device->GetVendor(), m_device->GetProduct(), size, sizeof(XboxOneButtonData));
                return Status::UnexpectedData;
            }

            OnInputReceived();
            DecodeInput(*buttonData, &m_rawInput);

            *rawData = m_rawInput;

            return Status::Success;
        }
        else if (buttonData->type == GIP_CMD_VIRTUAL_KEY) // Mode button (XBOX center button)
        {
            if (size < 6)
            {
                m_logger->Log(LogLevel::Error, "XboxOneController[%04x-%04x] Unexpected data size (%d < 6)", m_device->GetVendor(), m_device->GetProduct(), size);
                return Status::UnexpectedData;
            }

            m_rawInput.buttons[12] = buffer[4];

            if (buffer[1] == (GIP_OPT_ACK | GIP_OPT_INTERNAL))
            {
                Status result = WriteAckModeReport(*input_idx, buffer[2]);
                if (result != Status::Success)
                    return result;
            }

            *rawData = m_rawInput;

            return Status::Success;
        }

        return Status::NothingTodo;
    }

    // Sent last to every pad that has no entry of its own for them: many third-party pads, including
    // some that copy Microsoft's VID/PID, are detected but stay silent until they get these two.
    static const struct xboxone_init_packet xboxone_fallback_packets[] = {
        XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_pdp_led_on),
        XBOXONE_INIT_PKT(0x0000, 0x0000, xboxone_pdp_auth),
    };

    Status XboxOneController::SendInitPacket(uint16_t input_idx, const uint8_t *data, size_t length, uint8_t sequence)
    {
        std::vector<uint8_t> bufferOut(data, data + length);

        // Make sure packet sequence is incremented (Otherwise some controller will not work) (Like PDP)
        bufferOut[2] = sequence;

        Status result = m_outPipe[input_idx]->Write(bufferOut.data(), bufferOut.size());
        if (result != Status::Success)
            return result;

        /* This part of the code is needed to unqueue messages on certains controller (Like PDP)
           Otherwise, the controller might not work
        */
        uint8_t bufferIn[256];
        size_t size = sizeof(bufferIn);
        if (m_inPipe[input_idx]->Read(bufferIn, &size, 250 * 1000) == Status::Success && size > 0) // 250ms timeout
        {
            m_logger->Log(LogLevel::Info, "XboxOneController[%04x-%04x] Sent 0x%02X, pad answered 0x%02X (%d bytes)", m_device->GetVendor(), m_device->GetProduct(), data[0], bufferIn[0], (int)size);
            if (bufferIn[0] == GIP_CMD_INPUT)
                OnInputReceived();
        }
        else
        {
            m_logger->Log(LogLevel::Info, "XboxOneController[%04x-%04x] Sent 0x%02X, no answer", m_device->GetVendor(), m_device->GetProduct(), data[0]);
        }

        return Status::Success;
    }

    Status XboxOneController::SendInitBytes(uint16_t input_idx)
    {
        uint8_t packet_seq = 1;
        bool auth_sent = false;

        if (m_outPipe.size() <= input_idx)
            return Status::Success;

        for (const xboxone_init_packet &packet : xboxone_init_packets)
        {
            if (packet.idVendor != 0 && packet.idVendor != m_device->GetVendor())
                continue;
            if (packet.idProduct != 0 && packet.idProduct != m_device->GetProduct())
                continue;

            Status result = SendInitPacket(input_idx, packet.data, packet.len, packet_seq++);
            if (result != Status::Success)
                return result;

            auth_sent |= packet.data == xboxone_pdp_auth;
        }

        if (auth_sent)
            return Status::Success;

        // The pad already accepted its own packets, so a refusal here is not a failed start.
        for (const xboxone_init_packet &packet : xboxone_fallback_packets)
        {
            if (SendInitPacket(input_idx, packet.data, packet.len, packet_seq++) != Status::Success)
                m_logger->Log(LogLevel::Warning, "XboxOneController[%04x-%04x] Fallback init packet 0x%02X refused", m_device->GetVendor(), m_device->GetProduct(), packet.data[0]);
        }

        return Status::Success;
    }

    Status XboxOneController::WriteAckModeReport(uint16_t input_idx, uint8_t sequence)
    {
        uint8_t report[] = {
            GIP_CMD_ACK, GIP_OPT_INTERNAL,
            sequence,
            GIP_PL_LEN(9), 0x00, GIP_CMD_VIRTUAL_KEY, GIP_OPT_INTERNAL, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00};

        if (m_outPipe.size() <= input_idx)
            return Status::Success;

        return m_outPipe[input_idx]->Write(report, sizeof(report));
    }

    Status XboxOneController::SetRumble(uint16_t input_idx, const RumbleValue &rumble)
    {
        if (m_outPipe.size() <= input_idx)
            return Status::InvalidIndex;

        if (++m_rumble_sequence == GIP_SEQ0)
            m_rumble_sequence++;

        /* The last byte is the repeat count: with 0 the effect plays the on-period once and
           dies, and nothing resends it while the game holds the same amplitude. */
        const uint8_t rumble_data[]{
            GIP_CMD_RUMBLE, 0x00, m_rumble_sequence, GIP_PL_LEN(9),
            0x00, GIP_MOTOR_ALL,
            0x00, 0x00,
            (uint8_t)ScaleAmplitude(rumble.LowAmplitude(), GIP_MOTOR_LEVEL_MAX),
            (uint8_t)ScaleAmplitude(rumble.HighAmplitude(), GIP_MOTOR_LEVEL_MAX),
            0xff, 0x00, 0xff};

        return m_outPipe[input_idx]->Write(rumble_data, sizeof(rumble_data));
    }
} // namespace controllerlib
