// SPDX-License-Identifier: GPL-2.0-only
// OpenRadio Lab - Copyright (C) 2026 The OpenRadio Lab authors.
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License version 2 as published by the Free Software Foundation. See LICENSE.

// "What can I hear right now?" window: ranked suggestions with a Listen button.
#pragma once

#include "../learn/ListenNow.h"

#include <windows.h>
#include <functional>

namespace orl {

struct ListenNowHost {
    std::function<ListenContext()> context;                 // hour of day and what the receiver can tune
    std::function<void(double hz, int mode)> listen;
};

bool registerListenNowClass(HINSTANCE hi);
void showListenNow(HWND owner, HINSTANCE hi, HFONT font, ListenNowHost host);

} // namespace orl
