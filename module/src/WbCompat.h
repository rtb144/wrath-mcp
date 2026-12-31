/*
 * This file is part of mod-wrathbench, an AzerothCore module.
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Mark Beukers
 * Licensed under the MIT License; see LICENSE in the module's root.
 */

// Arithmetic on the core's wire formats, with no AzerothCore type in it.

#ifndef WB_COMPAT_H
#define WB_COMPAT_H

#include <cmath>
#include <cstdint>

namespace WrathBench
{
    // UNIT_FIELD_(RANGED_)ATTACK_POWER_MODS: the positive mods as an int16 in
    // the low half, the negative in the high (Unit::SetAttackPowerMods); their
    // sum is the mod the core adds to the base.
    inline int32_t AttackPowerModsOf(uint32_t v)
    {
        return int32_t(int16_t(uint16_t(v & 0xFFFF))) + int32_t(int16_t(uint16_t(v >> 16)));
    }

    // A fall's duration for a landing packet, rounded up: the core caps the
    // fall height it charges by this time (PlayerMovementMgr::HandleFall).
    inline uint32_t LandingFallMs(float seconds)
    {
        return seconds > 0.0f ? uint32_t(std::ceil(seconds * 1000.0f)) : 0u;
    }
}

#endif
