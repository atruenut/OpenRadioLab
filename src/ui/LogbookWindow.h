// SPDX-License-Identifier: GPL-2.0-only
// OpenRadio Lab - Copyright (C) 2026 The OpenRadio Lab authors.
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License version 2 as published by the Free Software Foundation. See LICENSE.

// The Logbook window: your list of catches, a one-click "log this", notes, CSV export and milestones.
#pragma once

#include "../learn/Logbook.h"

#include <windows.h>
#include <functional>

namespace orl {

struct LogbookHost {
    std::function<Logbook&()> book;
    std::function<void()> logNow;                           // add what the receiver is tuned to
    std::function<void()> changed;                          // the book was edited here: save it
    std::function<void(double hz, int mode)> listen;
    std::function<void()> exportCsv;
};

bool registerLogbookClass(HINSTANCE hi);
void showLogbook(HWND owner, HINSTANCE hi, HFONT font, LogbookHost host);
void logbookRefresh();                                      // call after an entry was added elsewhere

} // namespace orl
