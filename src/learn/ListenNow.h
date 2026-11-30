// SPDX-License-Identifier: GPL-2.0-only
// OpenRadio Lab - Copyright (C) 2026 The OpenRadio Lab authors.
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License version 2 as published by the Free Software Foundation. See LICENSE.

// "What can I hear right now?": a short, ranked list of well-known things worth tuning to, chosen from the local time of day,
// what the receiver can tune, and how big the antenna is. Rules of thumb about radio waves, not a live propagation forecast.
#pragma once

#include <string>
#include <vector>

namespace orl {

struct ListenContext {
    int hour = 12;               // local hour of day, 0..23
    double minHz = 24e6, maxHz = 1766e6;
    bool smallAntenna = true;    // a paper clip, a short whip, anything much shorter than the wavelength
};

struct Suggestion {
    double hz = 0;
    int mode = 0;                // 0 WFM, 1 NFM, 2 AM, 3 USB, 4 LSB, 5 CW
    std::string name, why;
    int score = 0;               // higher is a better bet right now
};

std::vector<Suggestion> listenNow(const ListenContext& c);

} // namespace orl
