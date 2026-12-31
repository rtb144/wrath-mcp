/*
 * This file is part of mod-wrathbench, an AzerothCore module.
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Mark Beukers
 * Licensed under the MIT License; see LICENSE in the module's root.
 */

// The bytes of landing and falling movement packets, run without an
// AzerothCore tree: WbMoveInfo.h includes nothing of the core's. Built and run
// by scripts/module-bounds.test.ts.

#include "WbMoveInfo.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace WrathBench;

static int failures = 0;

static void Check(bool ok, char const* what)
{
    if (ok)
        return;
    ++failures;
    std::printf("FAILED: %s\n", what);
}

struct Packet
{
    std::vector<uint8_t> bytes;

    template <typename T>
    Packet& operator<<(T v)
    {
        uint8_t raw[sizeof(T)];
        std::memcpy(raw, &v, sizeof(T));
        bytes.insert(bytes.end(), raw, raw + sizeof(T));
        return *this;
    }

    template <typename T>
    T At(size_t i) const
    {
        T v{};
        if (i + sizeof(T) <= bytes.size())
            std::memcpy(&v, bytes.data() + i, sizeof(T));
        return v;
    }
};

// flags u32, flags2 u16, time u32, x, y, z, o
static constexpr size_t HEAD = 4 + 2 + 4 + 16;
static constexpr uint32_t FORWARD = 0x00000001;

static Packet Send(uint32_t flags, bool inWater, FallInfo const* fall)
{
    Packet p;
    MoveInfo::Write(p, flags, inWater, false, 1000, 1.0f, 2.0f, 3.0f, 4.0f, 0.5f, fall, [] {});
    return p;
}

int main()
{
    FallInfo land;
    land.landing = true;
    land.timeMs = 1234;

    // A ledge walked off onto ground (MSG_MOVE_FALL_LAND, forward held).
    Packet const dry = Send(FORWARD, false, &land);
    Check(dry.At<uint32_t>(0) == FORWARD, "a dry landing is not FALLING");
    Check(dry.bytes.size() == HEAD + 4, "a dry landing has no pitch and no jump block");
    Check(dry.At<uint32_t>(HEAD) == 1234, "a dry landing carries the fall's time");

    // A ledge walked off into deep water (MSG_MOVE_START_SWIM).
    Packet const swim = Send(FORWARD | MoveInfo::WATERWALKING, true, &land);
    Check(swim.At<uint32_t>(0) == (FORWARD | MoveInfo::SWIMMING), "a swim landing is SWIMMING, not FALLING");
    Check(swim.bytes.size() == HEAD + 4 + 4, "a swim landing has a pitch and no jump block");
    Check(swim.At<float>(HEAD) == 0.5f, "a swim landing carries the pitch");
    Check(swim.At<uint32_t>(HEAD + 4) == 1234, "a swim landing carries the fall's time");

    // The end of a taxi flight: no flags of the caller's, a FALLING one stripped.
    Packet const taxi = Send(MoveInfo::FALLING, false, &land);
    Check(taxi.At<uint32_t>(0) == 0, "a taxi landing is not FALLING");
    Check(taxi.bytes.size() == HEAD + 4, "a taxi landing has no jump block");
    Check(taxi.At<uint32_t>(HEAD) == 1234, "a taxi landing carries the fall's time");

    // A body still on its arc keeps the flag and the block.
    FallInfo arc;
    arc.timeMs = 500;
    arc.zspeed = -7.0f;
    Packet const air = Send(FORWARD, true, &arc);
    Check(air.At<uint32_t>(0) == (FORWARD | MoveInfo::FALLING), "an arc is FALLING and never SWIMMING");
    Check(air.bytes.size() == HEAD + 4 + 16, "an arc has the jump block");
    Check(air.At<uint32_t>(HEAD) == 500 && air.At<float>(HEAD + 4) == -7.0f, "an arc carries its clock and speed");

    if (!failures)
        std::printf("ok\n");
    return failures;
}
