// SPDX-License-Identifier: GPL-2.0-only
// OpenRadio Lab - Copyright (C) 2026 The OpenRadio Lab authors.
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License version 2 as published by the Free Software Foundation. See LICENSE.

#include "Logbook.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace orl {
namespace {

std::string clean(const std::string& s, size_t max) {
    std::string o; for (char c : s) o += (c == '\t' || c == '\r' || c == '\n') ? ' ' : c;
    return o.substr(0, max);
}

std::string when(long long t) {
    if (t <= 0) return "";
    std::time_t tt = (std::time_t)t; char b[32];
    std::strftime(b, sizeof b, "%Y-%m-%d %H:%M", std::localtime(&tt));
    return b;
}

int hourOf(long long t) { std::time_t tt = (std::time_t)t; const std::tm* l = std::localtime(&tt); return l ? l->tm_hour : 0; }

bool isTimeStation(double hz) {
    static const double f[] = {3330e3, 5000e3, 7850e3, 10000e3, 14670e3, 15000e3, 20000e3};
    for (double x : f) if (std::fabs(hz - x) <= 2e3) return true;
    return false;
}

} // namespace

void Logbook::add(const LogEntry& e) {
    LogEntry x = e; x.what = clean(x.what, 80); x.note = clean(x.note, 160);
    e_.push_back(x);
}

bool Logbook::remove(size_t i) { if (i >= e_.size()) return false; e_.erase(e_.begin() + (long)i); return true; }
bool Logbook::setNote(size_t i, const std::string& n) { if (i >= e_.size()) return false; e_[i].note = clean(n, 160); return true; }

bool Logbook::save(const std::string& path) const {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    std::fprintf(f, "OpenRadioLab-logbook\t1\n");
    for (const auto& e : e_) std::fprintf(f, "%lld\t%.0f\t%d\t%.1f\t%d\t%s\t%s\n", e.t, e.hz, e.mode, e.levelDb, e.simulated ? 1 : 0, e.what.c_str(), e.note.c_str());
    return std::fclose(f) == 0;
}

bool Logbook::load(const std::string& path) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    std::vector<LogEntry> in; bool ok = false; char line[800];
    while (std::fgets(line, sizeof line, f)) {
        std::string t = line;
        while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back();
        std::vector<std::string> c; size_t a = 0;
        for (;;) { const size_t b = t.find('\t', a); if (b == std::string::npos) { c.push_back(t.substr(a)); break; } c.push_back(t.substr(a, b - a)); a = b + 1; }
        if (!ok) { if (c.empty() || c[0] != "OpenRadioLab-logbook") { std::fclose(f); return false; } ok = true; continue; }
        if (c.size() < 6) continue;
        LogEntry e; e.t = std::atoll(c[0].c_str()); e.hz = std::atof(c[1].c_str()); e.mode = std::max(0, std::min(5, std::atoi(c[2].c_str())));
        e.levelDb = std::atof(c[3].c_str()); e.simulated = std::atoi(c[4].c_str()) != 0; e.what = c[5]; if (c.size() > 6) e.note = c[6];
        if (e.hz < 1e3 || e.hz > 1e11 || in.size() >= 50000) continue;
        in.push_back(e);
    }
    std::fclose(f);
    if (!ok) return false;
    e_ = in;
    return true;
}

std::string Logbook::toCsv() const {
    static const char* modes[] = {"WFM", "NFM", "AM", "USB", "LSB", "CW"};
    auto q = [](const std::string& s) { std::string o = "\""; for (char c : s) { if (c == '"') o += "\"\""; else o += c; } return o + "\""; };
    std::string o = "when,frequency_hz,frequency_mhz,mode,level_dbfs,band_or_service,note,simulated\r\n";
    for (const auto& e : e_) {
        char b[120]; std::snprintf(b, sizeof b, ",%.0f,%.4f,%s,%.1f,", e.hz, e.hz / 1e6, modes[e.mode], e.levelDb);
        o += q(when(e.t)) + b + q(e.what) + "," + q(e.note) + "," + (e.simulated ? "yes" : "no") + "\r\n";
    }
    return o;
}

size_t Logbook::differentFrequencies() const {
    std::vector<double> f;
    for (const auto& e : e_) if (!e.simulated) f.push_back(e.hz);
    std::sort(f.begin(), f.end());
    size_t n = 0; double last = -1e18;
    for (double x : f) if (x - last > 1e3) { ++n; last = x; }
    return n;
}

std::vector<Milestone> Logbook::milestones() const {
    bool any = false, am = false, sw = false, ts = false, fm = false, ssb = false, cw = false, air = false, night = false, vhf = false;
    for (const auto& e : e_) {
        if (e.simulated) continue;
        any = true;
        if (e.hz >= 530e3 && e.hz <= 1710e3) am = true;
        if (e.hz >= 3e6 && e.hz < 30e6) sw = true;
        if (isTimeStation(e.hz)) ts = true;
        if (e.hz >= 87.5e6 && e.hz <= 108e6 && e.mode == 0) fm = true;
        if (e.mode == 3 || e.mode == 4) ssb = true;
        if (e.mode == 5) cw = true;
        if (e.hz >= 118e6 && e.hz <= 137e6) air = true;
        if ((e.hz >= 30e6 && e.hz < 87.5e6) || (e.hz > 108e6 && e.hz < 118e6) || (e.hz > 137e6 && e.hz < 1e9)) vhf = true;
        const int h = hourOf(e.t); if (h >= 22 || h < 5) night = true;
    }
    const size_t n = differentFrequencies();
    auto M = [](const char* a, const char* b, bool e) { Milestone m; m.name = a; m.how = b; m.earned = e; return m; };
    return {
        M("First catch", "Log anything you hear on the real receiver.", any),
        M("FM listener", "Log an FM broadcast station.", fm),
        M("Medium wave", "Log a station on the AM broadcast band (530 to 1700 kHz).", am),
        M("Shortwave", "Log anything between 3 and 30 MHz.", sw),
        M("Time keeper", "Log a time station: CHU (3330, 7850, 14670 kHz) or WWV (5, 10, 15 MHz).", ts),
        M("Sideband", "Log a voice on single sideband (USB or LSB).", ssb),
        M("Morse", "Log something heard in CW (Morse) mode.", cw),
        M("Airband", "Log something between 118 and 137 MHz.", air),
        M("Above the broadcast bands", "Log something on VHF or UHF that is not FM broadcast or airband.", vhf),
        M("Night owl", "Log something between 22:00 and 05:00.", night),
        M("Ten different", "Log ten different frequencies.", n >= 10),
        M("Twenty-five different", "Log twenty-five different frequencies.", n >= 25),
    };
}

} // namespace orl
