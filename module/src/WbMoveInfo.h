/*
 * This file is part of mod-wrathbench, an AzerothCore module.
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Mark Beukers
 * Licensed under the MIT License; see LICENSE in the module's root.
 */

// The layout of a synthesized MovementInfo (WorldSession::ReadMovementInfo),
// with no AzerothCore type in it, so module/test/moveinfo.cpp can read the
// bytes back. WbManager.cpp gathers the unit's state and asserts that the
// flag values here are the core's.

#ifndef WB_MOVE_INFO_H
#define WB_MOVE_INFO_H

#include <cstdint>

namespace WrathBench
{
    // The jump block of a falling client's MovementInfo
    // (WorldSession::ReadMovementInfo: after fallTime, when
    // MOVEMENTFLAG_FALLING is set: zspeed, sinAngle, cosAngle, xyspeed) and
    // the fall's own clock (fallTime, ms since it left the ground). zspeed is
    // the client's convention, negative upward (SMSG_MOVE_KNOCK_BACK sends
    // -speedZ, Unit::KnockbackFrom).
    struct FallInfo
    {
        uint32_t timeMs{0};
        float zspeed{0}, sinAngle{0}, cosAngle{1}, xyspeed{0};
        bool landing{false};    // the fall is over: timeMs, no FALLING, no block
    };

    namespace MoveInfo
    {
        constexpr uint32_t ONTRANSPORT  = 0x00000200;
        constexpr uint32_t FALLING      = 0x00001000;
        constexpr uint32_t SWIMMING     = 0x00200000;
        constexpr uint32_t FLYING       = 0x02000000;
        constexpr uint32_t WATERWALKING = 0x10000000;

        // Writes the MovementInfo to `p`. `moveFlags` carries the unit's flags;
        // FALLING, SWIMMING and WATERWALKING are settled here. `swimState` is
        // whether the unit is in water as the walk or the server has it.
        // `writeTransport` writes the transport block, and is called only when
        // `onTransport`.
        template <typename Packet, typename TransportWriter>
        void Write(Packet& p, uint32_t moveFlags, bool swimState, bool onTransport, uint32_t timeMs,
            float x, float y, float z, float o, float pitch, FallInfo const* fall, TransportWriter writeTransport)
        {
            if (onTransport)
                moveFlags |= ONTRANSPORT;
            bool const flying = (moveFlags & FLYING) != 0;
            // A body on an arc is falling: FALLING and the jump block, never
            // with FLYING (ReadMovementInfo strips FALLING beside CAN_FLY). No
            // FALLING without the block: the layout would then want one. A
            // landing packet is not falling; the core reads its fallTime with
            // or without the flag.
            bool const falling = fall && !fall->landing && !flying;
            if (falling)
                moveFlags |= FALLING;
            else
                moveFlags &= ~FALLING;
            // A caller's SWIMMING (an arc landing in water, TickArcs) stands
            // for the swim the packet starts, pitch and all.
            bool const swimming = !onTransport && !flying && !falling && ((moveFlags & SWIMMING) != 0 || swimState);
            if (swimming)
                moveFlags = (moveFlags | SWIMMING) & ~WATERWALKING;
            p << uint32_t(moveFlags);
            p << uint16_t(0);             // flags2
            p << uint32_t(timeMs);
            p << float(x) << float(y) << float(z) << float(o);
            if (onTransport)
                writeTransport();
            if (swimming || flying)
                p << float(pitch);
            p << uint32_t(falling || (fall && fall->landing) ? fall->timeMs : 0);   // fallTime
            if (falling)
                p << float(fall->zspeed) << float(fall->sinAngle) << float(fall->cosAngle) << float(fall->xyspeed);
        }
    }
}

#endif
