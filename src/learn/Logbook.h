// SPDX-License-Identifier: GPL-2.0-only
// OpenRadio Lab - Copyright (C) 2026 The OpenRadio Lab authors.
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License version 2 as published by the Free Software Foundation. See LICENSE.

// The Logbook: a short, quick record of what you have heard (frequency, time, strength, a note), with beginner milestones.
#pragma once

#include <string>
#include <vector>

namespace orl {

struct LogEntry {
    long long t = 0;                 // seconds since 1970
    double hz = 0;
    int mode = 0;                    // 0 WFM, 1 NFM, 2 AM, 3 USB, 4 LSB, 5 CW
    double levelDb = 0;              // signal level in dBFS when logged
    bool simulated = false;          // heard from the simulator, so it does not count towards milestones
    std::string what;                // the band or service
    std::string note;
};

struct Milestone { std::string name, how; bool earned = false; };

class Logbook {
public:
    size_t size() const { return e_.size(); }
    const std::vector<LogEntry>& entries() const { return e_; }
    void add(const LogEntry& e);
    bool remove(size_t i);
    bool setNote(size_t i, const std::string& note);
    void clear() { e_.clear(); }

    bool save(const std::string& path) const;
    bool load(const std::string& path);
    std::string toCsv() const;

    size_t differentFrequencies() const;                  // real (not simulated) entries, within 1 kHz counted once
    std::vector<Milestone> milestones() const;

private:
    std::vector<LogEntry> e_;
};

} // namespace orl
