// SPDX-License-Identifier: GPL-2.0-only
// OpenRadio Lab - Copyright (C) 2026 The OpenRadio Lab authors.
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License version 2 as published by the Free Software Foundation. See LICENSE.

#include "ListenNow.h"

#include <algorithm>

namespace orl {
namespace {

struct Entry {
    double hz; int mode; const char* name; const char* why;
    int night, day;          // 0..10: how good a bet at night / by day
    int small;               // 0..10: how well it works with a very small antenna
};

// Frequencies are the published ones (time signals) or band centres where stations are spread across the band.
const Entry kList[] = {
    {3330e3,  2, "CHU time signal, 3330 kHz",       "Canada's time station in Ottawa: a tick every second and a voice giving the time in English and French. Best at night here.", 9, 1, 8},
    {7850e3,  2, "CHU time signal, 7850 kHz",       "Canada's time station in Ottawa: a tick every second and a voice giving the time. Works evening and morning.", 7, 6, 8},
    {14670e3, 2, "CHU time signal, 14670 kHz",      "Canada's time station in Ottawa. The higher frequency carries best by day.", 2, 8, 8},
    {5000e3,  2, "WWV time signal, 5000 kHz",       "The US time station (Colorado): ticks and a voice announcing the time. Better at night.", 8, 2, 7},
    {10000e3, 2, "WWV time signal, 10000 kHz",      "The US time station (Colorado). The all-rounder: day and night.", 7, 7, 7},
    {15000e3, 2, "WWV time signal, 15000 kHz",      "The US time station (Colorado). Best by day.", 2, 7, 7},
    {1000e3,  2, "AM broadcast band (start near 1000 kHz)", "Stations every 10 kHz from 540 to 1700. By day you hear local ones; at night distant stations from far away come in. Tune up and down slowly.", 10, 5, 9},
    {6100e3,  2, "49 m shortwave broadcast band",   "International broadcasters in the evening and at night. Tune slowly through 5.9 to 6.2 MHz.", 9, 1, 7},
    {7300e3,  2, "41 m shortwave broadcast band",   "International broadcasters, good in the evening. Tune through 7.2 to 7.45 MHz.", 8, 3, 7},
    {9600e3,  2, "31 m shortwave broadcast band",   "International broadcasters, a good all-day band. Tune through 9.4 to 9.9 MHz.", 7, 7, 7},
    {11800e3, 2, "25 m shortwave broadcast band",   "International broadcasters, best by day. Tune through 11.6 to 12.1 MHz.", 2, 8, 6},
    {15500e3, 2, "19 m shortwave broadcast band",   "International broadcasters by day when the ionosphere is strong. Tune through 15.1 to 15.8 MHz.", 1, 8, 6},
    {7150e3,  4, "40 m amateur band, voice (lower sideband)", "Amateur radio operators talking. Busiest in the evening. Switch the main window to LSB.", 8, 4, 5},
    {3800e3,  4, "80 m amateur band, voice (lower sideband)", "Amateur radio operators, mostly local chats at night. Switch the main window to LSB.", 8, 0, 5},
    {14200e3, 3, "20 m amateur band, voice (upper sideband)", "Amateur radio operators worldwide, best by day and early evening. Switch the main window to USB.", 3, 8, 5},
    {7030e3,  5, "40 m Morse code",                  "Amateur Morse code (CW): listen for steady beeps; the Morse decoder window can read them.", 7, 4, 5},
    {27185e3, 2, "CB radio, channel 19",             "Short-range talk for truckers and hobbyists. Some days the band is full of chatter, some days silent.", 4, 5, 5},
    {162475e3, 1, "Weather radio, 162.475 MHz",       "Continuous weather forecasts from the local transmitter (also 162.400 and 162.550). Only if you are within roughly 50 km of one.", 5, 5, 2},
    {98e6,    0, "FM broadcast band",                "The most reliable thing to hear: use Scan in the main window to find the stations near you.", 6, 6, 5},
    {121.5e6, 2, "Aircraft emergency channel, 121.5 MHz", "Usually silent. Airband voice (118 to 137 MHz) is AM; it is busy near airports. Needs a decent antenna.", 3, 3, 1},
    {146.52e6, 1, "2 m amateur calling channel",     "Local amateur radio: short chats and repeaters. Usually quiet; needs a decent antenna.", 4, 4, 1},
    {1090e6,  1, "Aircraft transponders (ADS-B)",    "Use Tools, Aircraft tracker. Needs a proper antenna of about 7 cm with a view of the sky.", 5, 5, 1},
};

} // namespace

std::vector<Suggestion> listenNow(const ListenContext& c) {
    const bool night = c.hour >= 18 || c.hour < 6;
    std::vector<Suggestion> out;
    for (const Entry& e : kList) {
        if (e.hz < c.minHz || e.hz > c.maxHz) continue;
        Suggestion s; s.hz = e.hz; s.mode = e.mode; s.name = e.name; s.why = e.why;
        int score = (night ? e.night : e.day) * 10;
        if (c.hour >= 16 && c.hour < 18) score = (e.night + e.day) * 5;      // dusk and dawn: in between
        if (c.hour >= 6 && c.hour < 8)   score = (e.night + e.day) * 5;
        if (c.smallAntenna) score += e.small * 6; else score += 20;
        s.score = score;
        out.push_back(s);
    }
    std::stable_sort(out.begin(), out.end(), [](const Suggestion& a, const Suggestion& b) { return a.score > b.score; });
    return out;
}

} // namespace orl
