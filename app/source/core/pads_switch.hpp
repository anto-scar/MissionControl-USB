// Kind, connection and battery of a controller. Used by the app and by the overlay.
#pragma once
#include <switch.h>
#include <algorithm>
#include <iterator>

#include "platform.hpp"

namespace pads {

constexpr HidNpadIdType Ids[] = {HidNpadIdType_No1, HidNpadIdType_No2, HidNpadIdType_No3, HidNpadIdType_No4, HidNpadIdType_No5,
                                 HidNpadIdType_No6, HidNpadIdType_No7, HidNpadIdType_No8, HidNpadIdType_Handheld};
constexpr int SlotCount = static_cast<int>(std::size(Ids));

inline bool Style(u32 styles, HidNpadStyleTag *out) {
    for (const HidNpadStyleTag style : {HidNpadStyleTag_NpadFullKey, HidNpadStyleTag_NpadHandheld, HidNpadStyleTag_NpadJoyDual,
                                        HidNpadStyleTag_NpadJoyLeft, HidNpadStyleTag_NpadJoyRight}) {
        if (styles & style) {
            *out = style;
            return true;
        }
    }
    return false;
}

inline platform::PadLink Link(int slot) {
    u8 type = 0;
    if (R_FAILED(hidGetNpadInterfaceType(Ids[slot], &type)))
        return platform::PadLink::Unknown;
    switch (type) {
        case HidNpadInterfaceType_Bluetooth: return platform::PadLink::Bluetooth;
        case HidNpadInterfaceType_Rail: return platform::PadLink::Rails;
        case HidNpadInterfaceType_USB: return platform::PadLink::Usb;
        default: return platform::PadLink::Unknown;
    }
}

inline platform::Pad Describe(int slot, HidNpadStyleTag style) {
    using platform::PadKind;
    platform::Pad pad;
    pad.slot = slot;
    pad.kind = style == HidNpadStyleTag_NpadFullKey ? PadKind::Pro : style == HidNpadStyleTag_NpadHandheld ? PadKind::Handheld :
               style == HidNpadStyleTag_NpadJoyDual ? PadKind::JoyConPair : style == HidNpadStyleTag_NpadJoyLeft ? PadKind::JoyConLeft : PadKind::JoyConRight;
    pad.link = Link(slot);

    // The level goes from 0 to 4. Two separate halves show the lower one
    HidPowerInfo power[2] = {};
    const bool split = pad.kind == PadKind::JoyConPair || pad.kind == PadKind::Handheld;
    if (split)
        hidGetNpadPowerInfoSplit(Ids[slot], &power[0], &power[1]);
    else
        hidGetNpadPowerInfoSingle(Ids[slot], &power[0]);
    const u32 level = split ? std::min(power[0].battery_level, power[1].battery_level) : power[0].battery_level;
    pad.charging = power[0].is_charging || (split && power[1].is_charging);
    // Wired pads without a battery report an empty one while powered by the cable
    if (level > 0 || !power[0].is_powered)
        pad.battery = static_cast<int>(std::min<u32>(level, 4)) * 25;
    return pad;
}

} // namespace pads
