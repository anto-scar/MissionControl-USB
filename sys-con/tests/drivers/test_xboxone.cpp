#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "drivers/XboxOneController.h"
#include "mocks/Logger.h"
#include "mocks/Device.h"
#include "mocks/USBInterface.h"
#include "mocks/USBEndpoint.h"
#include <array>
#include <chrono>
#include <thread>
#include <cstring>

using namespace controllerlib;

MATCHER_P2(BufferMatches, expected, size, "Matches buffer content")
{
    return std::memcmp(arg, expected, size) == 0;
}

TEST(Controller, test_xboxone_unknown_controller_init)
{
    ControllerConfig config;

    auto mockUSBEndpointIn = std::make_unique<MockUSBEndpoint>(IUSBEndpoint::USB_ENDPOINT_IN);
    auto mockUSBEndpointOut = std::make_unique<MockUSBEndpoint>(IUSBEndpoint::USB_ENDPOINT_OUT);
    EXPECT_CALL(*mockUSBEndpointIn, Open).WillOnce(testing::Return(Status::Success));
    EXPECT_CALL(*mockUSBEndpointOut, Open).WillOnce(testing::Return(Status::Success));

    uint8_t power_on[] = {0x05, 0x20, 0x01, 0x01, 0x00};
    uint8_t led_on[] = {0x0a, 0x20, 0x02, 0x03, 0x00, 0x01, 0x14};
    uint8_t auth[] = {0x06, 0x20, 0x03, 0x02, 0x01, 0x00};
    testing::InSequence sequence;
    EXPECT_CALL(*mockUSBEndpointOut, Write(BufferMatches(power_on, sizeof(power_on)), sizeof(power_on))).WillOnce(testing::Return(Status::Success));
    EXPECT_CALL(*mockUSBEndpointOut, Write(BufferMatches(led_on, sizeof(led_on)), sizeof(led_on))).WillOnce(testing::Return(Status::Success));
    EXPECT_CALL(*mockUSBEndpointOut, Write(BufferMatches(auth, sizeof(auth)), sizeof(auth))).WillOnce(testing::Return(Status::Success));

    XboxOneController controller(std::make_unique<MockDevice>(0x1234, 0x1234, std::make_unique<MockUSBInterface>(std::move(mockUSBEndpointIn), std::move(mockUSBEndpointOut))), config, std::make_unique<MockLogger>());
    EXPECT_EQ(controller.Initialize(), Status::Success);
}
/*
TEST(Controller, test_xboxone_pdp_controller_init)
{
    ControllerConfig config;

    auto mockUSBEndpointIn = std::make_unique<MockUSBEndpoint>(IUSBEndpoint::USB_ENDPOINT_IN);
    auto mockUSBEndpointOut = std::make_unique<MockUSBEndpoint>(IUSBEndpoint::USB_ENDPOINT_OUT);
    EXPECT_CALL(*mockUSBEndpointIn, Open).WillOnce(testing::Return(Status::Success));
    EXPECT_CALL(*mockUSBEndpointOut, Open).WillOnce(testing::Return(Status::Success));

    uint8_t buffer1[] = {0x05, 0x20, 0x01, 0x01, 0x00};
    uint8_t buffer2[] = {0x05, 0x06, 0x07, 0x08}; // Second expected buffer
    uint8_t buffer3[] = {0x09, 0x0A, 0x0B, 0x0C}; // Third expected buffer

    testing::Sequence seq;

    EXPECT_CALL(*mockUSBEndpointOut, Write(BufferMatches(buffer1, sizeof(buffer1)), sizeof(buffer1)))
        .InSequence(seq)
        .WillOnce(testing::Return(Status::Success));

    EXPECT_CALL(*mockUSBEndpointOut, Write(testing::ElementsAreArray(buffer2, sizeof(buffer2)), sizeof(buffer2)))
        .InSequence(seq)
        .WillOnce(testing::Return(Status::Success));

    EXPECT_CALL(*mockUSBEndpointOut, Write(testing::ElementsAreArray(buffer3, sizeof(buffer3)), sizeof(buffer3)))
        .InSequence(seq)
        .WillOnce(testing::Return(Status::Success));

    XboxOneController controller(std::make_unique<MockDevice>(0x1234, 0x1234, std::make_unique<MockUSBInterface>(std::move(mockUSBEndpointIn), std::move(mockUSBEndpointOut))), config, std::make_unique<MockLogger>());
    EXPECT_EQ(controller.Initialize(), Status::Success);
}
*/
TEST(Controller, test_xboxone_s_init)
{
    ControllerConfig config;

    auto mockUSBEndpointIn = std::make_unique<MockUSBEndpoint>(IUSBEndpoint::USB_ENDPOINT_IN);
    auto mockUSBEndpointOut = std::make_unique<MockUSBEndpoint>(IUSBEndpoint::USB_ENDPOINT_OUT);
    EXPECT_CALL(*mockUSBEndpointIn, Open).WillOnce(testing::Return(Status::Success));
    EXPECT_CALL(*mockUSBEndpointOut, Open).WillOnce(testing::Return(Status::Success));

    EXPECT_CALL(*mockUSBEndpointOut, Write(testing::_, testing::_))
        .Times(5) // power on, two model packets, then the two fallback packets
        .WillRepeatedly(testing::Return(Status::Success));

    XboxOneController controller(std::make_unique<MockDevice>(0x045e, 0x0b00, std::make_unique<MockUSBInterface>(std::move(mockUSBEndpointIn), std::move(mockUSBEndpointOut))), config, std::make_unique<MockLogger>());
    EXPECT_EQ(controller.Initialize(), Status::Success);
}

TEST(Controller, test_xboxone_silent_pad_is_retried_until_input)
{
    ControllerConfig config;

    auto mockUSBEndpointIn = std::make_unique<testing::NiceMock<MockUSBEndpoint>>(IUSBEndpoint::USB_ENDPOINT_IN);
    auto mockUSBEndpointOut = std::make_unique<testing::NiceMock<MockUSBEndpoint>>(IUSBEndpoint::USB_ENDPOINT_OUT);
    auto *in = mockUSBEndpointIn.get();
    auto *out = mockUSBEndpointOut.get();

    int writes = 0;
    bool pressed = false;
    IUSBEndpoint::EndpointDescriptor descriptor{};
    descriptor.wMaxPacketSize = 64;
    ON_CALL(*in, GetDescriptor).WillByDefault(testing::Return(&descriptor));
    ON_CALL(*in, Open).WillByDefault(testing::Return(Status::Success));
    ON_CALL(*out, Open).WillByDefault(testing::Return(Status::Success));
    ON_CALL(*out, Write(testing::_, testing::_)).WillByDefault([&](const uint8_t *, size_t) { writes++; return Status::Success; });
    ON_CALL(*in, Read).WillByDefault([&](uint8_t *buffer, size_t *size, uint32_t) {
        if (!pressed)
            return Status::Timeout;
        pressed = false;
        *size = 18;
        std::memset(buffer, 0, *size);
        buffer[0] = 0x20;
        return Status::Success;
    });

    XboxOneController controller(std::make_unique<MockDevice>(0x0e6f, 0x02b8, std::make_unique<MockUSBInterface>(std::move(mockUSBEndpointIn), std::move(mockUSBEndpointOut))), config, std::make_unique<testing::NiceMock<MockLogger>>());
    ASSERT_EQ(controller.Initialize(), Status::Success);
    EXPECT_EQ(writes, 4); // power on, led, two authentication packets

    NormalizedButtonData data;
    uint16_t idx = 0;
    (void)controller.ReadInput(&data, &idx, 0);
    EXPECT_EQ(writes, 4); // too early to retry

    std::this_thread::sleep_for(std::chrono::milliseconds(3100));
    (void)controller.ReadInput(&data, &idx, 0);
    EXPECT_EQ(writes, 7); // first retry: three packets

    pressed = true;
    EXPECT_EQ(controller.ReadInput(&data, &idx, 0), Status::Success);

    std::this_thread::sleep_for(std::chrono::milliseconds(3100));
    (void)controller.ReadInput(&data, &idx, 0);
    EXPECT_EQ(writes, 7); // the pad works: left alone from now on
}
