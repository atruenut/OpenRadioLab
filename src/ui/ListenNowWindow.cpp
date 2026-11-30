// SPDX-License-Identifier: GPL-2.0-only
// OpenRadio Lab - Copyright (C) 2026 The OpenRadio Lab authors.
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License version 2 as published by the Free Software Foundation. See LICENSE.

#include "ListenNowWindow.h"

#include "../Util.h"

#include <commctrl.h>
#include <algorithm>
#include <cstdio>

namespace orl {
namespace {

const char* kClass = "ORLListenNowWindow";
enum { L_LIST = 1, L_LISTEN, L_SMALL, L_WHY, L_HEAD };

struct State {
    HWND self = nullptr; HFONT font = nullptr; int dpi = 96;
    ListenNowHost host;
    std::vector<Suggestion> items;
} N;

int S(int v) { return MulDiv(v, N.dpi, 96); }
HWND H(int id) { return GetDlgItem(N.self, id); }
int sel() { return (int)SendMessageA(H(L_LIST), LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED); }

void fill() {
    ListenContext c = N.host.context ? N.host.context() : ListenContext();
    c.smallAntenna = SendMessageA(H(L_SMALL), BM_GETCHECK, 0, 0) == BST_CHECKED;
    N.items = listenNow(c);
    static const char* modes[] = {"WFM", "NFM", "AM", "USB", "LSB", "CW"};
    HWND lv = H(L_LIST);
    SendMessageA(lv, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(lv);
    for (size_t i = 0; i < N.items.size(); ++i) {
        const Suggestion& s = N.items[i];
        LVITEMA it{}; it.mask = LVIF_TEXT; it.iItem = (int)i; it.pszText = (LPSTR)s.name.c_str();
        SendMessageA(lv, LVM_INSERTITEMA, 0, (LPARAM)&it);
        const std::string f = formatFrequency(s.hz);
        ListView_SetItemText(lv, (int)i, 1, (LPSTR)f.c_str());
        ListView_SetItemText(lv, (int)i, 2, (LPSTR)modes[std::max(0, std::min(5, s.mode))]);
    }
    SendMessageA(lv, WM_SETREDRAW, TRUE, 0);
    if (!N.items.empty()) ListView_SetItemState(lv, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    char b[200];
    const bool night = c.hour >= 18 || c.hour < 6;
    std::snprintf(b, sizeof b, "It is %02d:00 here (%s). Best bets first for %s%s.", c.hour, night ? "night: low shortwave and AM travel far" : "day: higher shortwave bands travel best",
                  c.smallAntenna ? "a very small antenna" : "a proper antenna", c.minHz > 1e6 ? ". This receiver cannot tune below shortwave, so those are left out" : "");
    SetWindowTextA(H(L_HEAD), b);
}

void showWhy() {
    const int i = sel();
    SetWindowTextA(H(L_WHY), i >= 0 && i < (int)N.items.size() ? N.items[i].why.c_str() : "Select a line to read about it. Double-click to listen.");
}

void layout() {
    RECT rc; GetClientRect(N.self, &rc);
    const int m = S(10), W = (int)rc.right, Hh = (int)rc.bottom;
    SetWindowPos(H(L_HEAD), nullptr, m, m, W - 2 * m, S(36), SWP_NOZORDER);
    SetWindowPos(H(L_SMALL), nullptr, m, m + S(40), S(420), S(22), SWP_NOZORDER);
    SetWindowPos(H(L_LISTEN), nullptr, W - m - S(110), m + S(38), S(110), S(28), SWP_NOZORDER);
    const int whyH = S(64), top = m + S(72);
    SetWindowPos(H(L_LIST), nullptr, m, top, W - 2 * m, Hh - top - whyH - 2 * m, SWP_NOZORDER);
    SetWindowPos(H(L_WHY), nullptr, m, Hh - whyH - m, W - 2 * m, whyH, SWP_NOZORDER);
    const int lw = W - 2 * m - S(24);
    SendMessageA(H(L_LIST), LVM_SETCOLUMNWIDTH, 0, std::max(S(200), lw - S(110) - S(60)));
    SendMessageA(H(L_LIST), LVM_SETCOLUMNWIDTH, 1, S(110));
    SendMessageA(H(L_LIST), LVM_SETCOLUMNWIDTH, 2, S(60));
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CREATE: {
            N.self = h;
            auto mk = [&](const char* cls, const char* text, DWORD style, DWORD ex, int id) {
                HWND c = CreateWindowExA(ex, cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, h, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(c, WM_SETFONT, (WPARAM)N.font, TRUE);
                return c;
            };
            mk("STATIC", "", 0, 0, L_HEAD);
            mk("BUTTON", "My antenna is very small (a paper clip or short whip)", BS_AUTOCHECKBOX | WS_TABSTOP, 0, L_SMALL);
            SendMessageA(H(L_SMALL), BM_SETCHECK, BST_CHECKED, 0);
            mk("BUTTON", "Listen", BS_PUSHBUTTON | WS_TABSTOP, 0, L_LISTEN);
            HWND lv = mk(WC_LISTVIEWA, "", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP, WS_EX_CLIENTEDGE, L_LIST);
            ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            const char* cols[3] = {"What", "Frequency", "Mode"};
            for (int c = 0; c < 3; ++c) { LVCOLUMNA col{}; col.mask = LVCF_TEXT | LVCF_WIDTH; col.pszText = (LPSTR)cols[c]; col.cx = 100; SendMessageA(lv, LVM_INSERTCOLUMNA, c, (LPARAM)&col); }
            mk("STATIC", "", 0, WS_EX_STATICEDGE, L_WHY);
            layout(); fill(); showWhy();
            return 0;
        }
        case WM_SIZE: layout(); return 0;
        case WM_GETMINMAXINFO: { auto* mm = (MINMAXINFO*)l; mm->ptMinTrackSize.x = S(560); mm->ptMinTrackSize.y = S(380); return 0; }
        case WM_NOTIFY: {
            auto* nm = (NMHDR*)l;
            if (nm->idFrom == L_LIST) {
                if (nm->code == LVN_ITEMCHANGED && (((NMLISTVIEW*)l)->uChanged & LVIF_STATE)) showWhy();
                else if (nm->code == NM_DBLCLK) { const int i = sel(); if (i >= 0 && N.host.listen) N.host.listen(N.items[i].hz, N.items[i].mode); }
            }
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(w) == L_LISTEN) { const int i = sel(); if (i >= 0 && i < (int)N.items.size() && N.host.listen) N.host.listen(N.items[i].hz, N.items[i].mode); }
            else if (LOWORD(w) == L_SMALL) { fill(); showWhy(); }
            return 0;
        case WM_CLOSE: DestroyWindow(h); return 0;
        case WM_DESTROY: N.self = nullptr; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

} // namespace

bool registerListenNowClass(HINSTANCE hi) {
    WNDCLASSA wc{};
    wc.lpfnWndProc = proc; wc.hInstance = hi; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.lpszClassName = kClass;
    return RegisterClassA(&wc) != 0;
}

void showListenNow(HWND owner, HINSTANCE hi, HFONT font, ListenNowHost host) {
    N.host = std::move(host);
    if (N.self) { ShowWindow(N.self, SW_RESTORE); SetForegroundWindow(N.self); fill(); showWhy(); return; }
    N.font = font;
    HDC dc = GetDC(nullptr); N.dpi = GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(nullptr, dc);
    CreateWindowExA(0, kClass, "OpenRadio Lab - What can I hear right now?", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, S(760), S(560), owner, nullptr, hi, nullptr);
}

} // namespace orl
