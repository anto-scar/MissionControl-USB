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
#include "switch_types.hpp"

/* Conversion helpers for the 0x3F "simple" input report used by Switch pads before (or instead of) the full 0x30 report. */
namespace ams::controller::generic_report {

    struct ButtonMapping {
        u16 mask;
        SwitchButton button;
    };

    constexpr ButtonMapping ButtonMap[] = {
        { BIT(0),  SwitchButton::B       },
        { BIT(1),  SwitchButton::A       },
        { BIT(2),  SwitchButton::Y       },
        { BIT(3),  SwitchButton::X       },
        { BIT(4),  SwitchButton::L       },
        { BIT(5),  SwitchButton::R       },
        { BIT(6),  SwitchButton::ZL      },
        { BIT(7),  SwitchButton::ZR      },
        { BIT(8),  SwitchButton::Minus   },
        { BIT(9),  SwitchButton::Plus    },
        { BIT(10), SwitchButton::StickL  },
        { BIT(11), SwitchButton::StickR  },
        { BIT(12), SwitchButton::Home    },
        { BIT(13), SwitchButton::Capture },
    };

    constexpr SwitchButtons DecodeButtons(ButtonsType<2> raw, u8 hat) {
        const u16 bits = raw[0] | (raw[1] << 8);

        SwitchButtons buttons;
        for (const auto &entry : ButtonMap) {
            buttons.SetIf(entry.button, (bits & entry.mask) != 0);
        }

        const auto dpad = SwitchGenericDirectionalPad(DirectionalPadType<0, 8>{hat});
        buttons.SetIf(SwitchButton::Up,    dpad.IsUp());
        buttons.SetIf(SwitchButton::Right, dpad.IsRight());
        buttons.SetIf(SwitchButton::Down,  dpad.IsDown());
        buttons.SetIf(SwitchButton::Left,  dpad.IsLeft());

        return buttons;
    }

    constexpr ButtonsType<2> EncodeButtons(SwitchButtons buttons) {
        u16 bits = 0;
        for (const auto &entry : ButtonMap) {
            if (buttons.Test(entry.button)) {
                bits |= entry.mask;
            }
        }

        return { static_cast<u8>(bits), static_cast<u8>(bits >> 8) };
    }

    constexpr u8 EncodeHat(SwitchButtons buttons) {
        /* Opposite directions cancel each other out. */
        const int x = static_cast<int>(buttons.Test(SwitchButton::Right)) - static_cast<int>(buttons.Test(SwitchButton::Left));
        const int y = static_cast<int>(buttons.Test(SwitchButton::Down))  - static_cast<int>(buttons.Test(SwitchButton::Up));

        constexpr u8 Hats[3][3] = {
            { 7, 0, 1 },
            { 6, 8, 2 },
            { 5, 4, 3 },
        };

        return Hats[y + 1][x + 1];
    }

    /* The Y axis of the simple report grows downwards, the one of the full report grows upwards. */
    constexpr SwitchAnalogStick DecodeStick(AnalogStickType<u16> raw) {
        SwitchAnalogStick stick;
        stick.SetValuesFrom(raw.x, static_cast<u16>(~raw.y));
        return stick;
    }

    constexpr AnalogStickType<u16> EncodeStick(SwitchAnalogStick stick) {
        constexpr u32 Max = SwitchAnalogStick::MaximumValue;
        return {
            .x = static_cast<u16>((stick.GetX() * 0xFFFFu + Max / 2) / Max),
            .y = static_cast<u16>((stick.GetYInverted() * 0xFFFFu + Max / 2) / Max)
        };
    }

}
