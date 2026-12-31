/*
 * This file is part of mod-wrathbench, an AzerothCore module.
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Mark Beukers
 * Licensed under the MIT License; see LICENSE in the module's root.
 */

// WbCompat.h, run without an AzerothCore tree by
// scripts/module-route.test.ts. Prints one line per failed check.

#include "WbCompat.h"

#include <cstdio>

using namespace WrathBench;

static int failed = 0;

static void Check(bool ok, char const* what)
{
    if (!ok)
    {
        std::printf("FAIL %s\n", what);
        ++failed;
    }
}

int main()
{
    Check(AttackPowerModsOf(0) == 0, "no mods");
    Check(AttackPowerModsOf(0x00000064u) == 100, "positive half");
    Check(AttackPowerModsOf(0xFFCE0000u) == -50, "negative half");
    Check(AttackPowerModsOf(0xFFCE0064u) == 50, "both halves");
    Check(LandingFallMs(0.0f) == 0, "no fall");
    Check(LandingFallMs(-1.0f) == 0, "negative time");
    Check(LandingFallMs(1.5f) == 1500, "whole milliseconds");
    Check(LandingFallMs(0.0001f) == 1, "rounds up");
    if (!failed)
        std::printf("ok\n");
    return failed;
}
