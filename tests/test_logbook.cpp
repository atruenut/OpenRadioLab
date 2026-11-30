// SPDX-License-Identifier: GPL-2.0-only
// OpenRadio Lab - Copyright (C) 2026 The OpenRadio Lab authors.
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License version 2 as published by the Free Software Foundation. See LICENSE.

#include "../src/learn/Logbook.h"

#include <cstdio>
#include <ctime>

using namespace orl;
static int g_fail = 0;
#define CHECK(c, ...) do { if (!(c)) { ++g_fail; std::printf("  FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static int earned(const Logbook& b) { int n = 0; for (auto& m : b.milestones()) n += m.earned; return n; }
static bool has(const Logbook& b, const char* name) { for (auto& m : b.milestones()) if (m.name == name) return m.earned; return false; }

int main() {
    Logbook b;
    CHECK(earned(b) == 0, "milestones earned on an empty book");
    LogEntry e; e.t = 1700000000; e.hz = 3330e3; e.mode = 2; e.levelDb = -50; e.what = "Shortwave"; e.note = "CHU,\ttick";
    b.add(e);
    CHECK(has(b, "First catch") && has(b, "Shortwave") && has(b, "Time keeper") && !has(b, "FM listener"), "wrong milestones for CHU");
    LogEntry sim = e; sim.hz = 98e6; sim.mode = 0; sim.simulated = true; b.add(sim);
    CHECK(!has(b, "FM listener") && b.differentFrequencies() == 1, "simulated entries counted");
    LogEntry fm = e; fm.hz = 98.1e6; fm.mode = 0; b.add(fm);
    CHECK(has(b, "FM listener"), "FM not earned");
    for (int i = 0; i < 12; ++i) { LogEntry x = e; x.hz = 1000e3 + i * 10e3; b.add(x); x.hz += 100; b.add(x); }   // near-duplicates within 1 kHz? no: 100 Hz apart
    CHECK(b.differentFrequencies() == 14, "different frequencies %zu, want 14", b.differentFrequencies());
    CHECK(has(b, "Ten different") && !has(b, "Twenty-five different") && has(b, "Medium wave"), "count milestones wrong");
    CHECK(b.setNote(0, "line1\nline2") && b.entries()[0].note == "line1 line2", "note not sanitised");
    CHECK(b.save("build/_log.tsv"), "save");
    Logbook c; CHECK(c.load("build/_log.tsv") && c.size() == b.size(), "load size %zu vs %zu", c.size(), b.size());
    CHECK(c.entries()[0].hz == 3330e3 && c.entries()[1].simulated, "fields lost");
    CHECK(c.toCsv().find("3.3300") != std::string::npos && c.toCsv().find("line1 line2") != std::string::npos, "csv");
    CHECK(!c.load("build/nothing_here.tsv"), "loaded a missing file");
    std::FILE* f = std::fopen("build/_bad.tsv", "wb"); std::fputs("junk\n", f); std::fclose(f);
    CHECK(!c.load("build/_bad.tsv"), "loaded junk");
    CHECK(b.remove(0) && !b.remove(9999), "remove");
    std::remove("build/_log.tsv"); std::remove("build/_bad.tsv");
    std::printf("%s (%d failure%s)\n", g_fail ? "FAILED" : "ALL LOGBOOK TESTS PASSED", g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}
