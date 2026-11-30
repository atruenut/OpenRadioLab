// SPDX-License-Identifier: GPL-2.0-only
// OpenRadio Lab - Copyright (C) 2026 The OpenRadio Lab authors.
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License version 2 as published by the Free Software Foundation. See LICENSE.

#include "../src/learn/ListenNow.h"

#include <cstdio>
#include <cmath>

using namespace orl;
static int g_fail = 0;
#define CHECK(c, ...) do { if (!(c)) { ++g_fail; std::printf("  FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

int main() {
    ListenContext c; c.minHz = 100e3; c.maxHz = 1766e6; c.smallAntenna = true;
    c.hour = 22; auto night = listenNow(c);
    c.hour = 13; auto day = listenNow(c);
    CHECK(!night.empty() && !day.empty(), "empty list");
    std::printf("night #1 %s, day #1 %s\n", night[0].name.c_str(), day[0].name.c_str());
    CHECK(night[0].hz < 12e6, "a small antenna at night should lead with AM/shortwave, got %s", night[0].name.c_str());
    // the day list should rank 10 MHz or higher time/broadcast signals above 3.3 MHz CHU
    int pos3330 = -1, pos14670 = -1;
    for (size_t i = 0; i < day.size(); ++i) { if (day[i].hz == 3330e3) pos3330 = (int)i; if (day[i].hz == 14670e3) pos14670 = (int)i; }
    CHECK(pos14670 >= 0 && pos3330 >= 0 && pos14670 < pos3330, "daytime CHU order wrong");
    pos3330 = pos14670 = -1;
    for (size_t i = 0; i < night.size(); ++i) { if (night[i].hz == 3330e3) pos3330 = (int)i; if (night[i].hz == 14670e3) pos14670 = (int)i; }
    CHECK(pos3330 < pos14670, "night CHU order wrong");
    ListenContext v; v.minHz = 24e6; v.maxHz = 1766e6; v.hour = 22;
    for (auto& s : listenNow(v)) CHECK(s.hz >= 24e6, "HF suggested to a VHF-only receiver: %s", s.name.c_str());
    CHECK(!listenNow(v).empty(), "no VHF suggestions");
    std::printf("%s (%d failure%s)\n", g_fail ? "FAILED" : "ALL LISTEN-NOW TESTS PASSED", g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}
