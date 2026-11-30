// SPDX-License-Identifier: GPL-2.0-only
// OpenRadio Lab - Copyright (C) 2026 The OpenRadio Lab authors.
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License version 2 as published by the Free Software Foundation. See LICENSE.

#include "LogbookWindow.h"

#include "../Util.h"

#include <commctrl.h>
#include <algorithm>
#include <cstdio>
#include <ctime>

namespace orl {
namespace {

const char* kClass = "ORLLogbookWindow";
enum { G_LIST = 1, G_LOG, G_LISTEN, G_DEL, G_CSV, G_NOTEL, G_NOTE, G_NOTESAVE, G_MILE, G_SUM };
const int kCols = 6;

struct State {
    HWND self = nullptr; HFONT font = nullptr; int dpi = 96;
    LogbookHost host;
    std::vector<size_t> order;             // list row -> index in the book (newest first, or sorted)
    int sortCol = -1; bool sortAsc = true;
} B;

int S(int v) { return MulDiv(v, B.dpi, 96); }
HWND H(int id) { return GetDlgItem(B.self, id); }
int sel() { return (int)SendMessageA(H(G_LIST), LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED); }
int selIndex() { const int s = sel(); return (s >= 0 && s < (int)B.order.size()) ? (int)B.order[(size_t)s] : -1; }

std::string whenText(long long t) {
    std::time_t tt = (std::time_t)t; char b[32];
    std::strftime(b, sizeof b, "%Y-%m-%d %H:%M", std::localtime(&tt));
    return b;
}

void markSort() {
    static const char* names[kCols] = {"When", "Frequency", "Mode", "Strength", "Band or service", "Your note"};
    for (int c = 0; c < kCols; ++c) {
        std::string t = names[c]; if (c == B.sortCol) t += B.sortAsc ? "  ^" : "  v";
        LVCOLUMNA col{}; col.mask = LVCF_TEXT; col.pszText = (LPSTR)t.c_str();
        SendMessageA(H(G_LIST), LVM_SETCOLUMNA, c, (LPARAM)&col);
    }
}

void fill(int keepIndex = -2) {
    if (!B.host.book) return;
    Logbook& bk = B.host.book();
    int keep = keepIndex; if (keep == -2) keep = selIndex();
    const auto& v = bk.entries();
    B.order.clear(); for (size_t i = 0; i < v.size(); ++i) B.order.push_back(i);
    if (B.sortCol < 0) std::reverse(B.order.begin(), B.order.end());          // newest first
    else std::stable_sort(B.order.begin(), B.order.end(), [&](size_t a, size_t b) {
        const LogEntry &x = v[a], &y = v[b]; double p = 0, q = 0; int t = 0;
        switch (B.sortCol) { case 0: p = (double)x.t; q = (double)y.t; break; case 1: p = x.hz; q = y.hz; break; case 2: p = x.mode; q = y.mode; break;
            case 3: p = x.levelDb; q = y.levelDb; break; case 4: t = x.what.compare(y.what); break; default: t = x.note.compare(y.note); break; }
        if (B.sortCol == 4 || B.sortCol >= 5) return B.sortAsc ? t < 0 : t > 0;
        return B.sortAsc ? p < q : p > q;
    });
    static const char* modes[] = {"WFM", "NFM", "AM", "USB", "LSB", "CW"};
    HWND lv = H(G_LIST);
    SendMessageA(lv, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(lv);
    for (size_t k = 0; k < B.order.size(); ++k) {
        const LogEntry& e = v[B.order[k]];
        const std::string w = whenText(e.t) + (e.simulated ? " (sim)" : "");
        LVITEMA it{}; it.mask = LVIF_TEXT; it.iItem = (int)k; it.pszText = (LPSTR)w.c_str();
        SendMessageA(lv, LVM_INSERTITEMA, 0, (LPARAM)&it);
        const std::string f = formatFrequency(e.hz); char lv2[24]; std::snprintf(lv2, sizeof lv2, "%.0f dBFS", e.levelDb);
        ListView_SetItemText(lv, (int)k, 1, (LPSTR)f.c_str()); ListView_SetItemText(lv, (int)k, 2, (LPSTR)modes[std::max(0, std::min(5, e.mode))]);
        ListView_SetItemText(lv, (int)k, 3, lv2); ListView_SetItemText(lv, (int)k, 4, (LPSTR)e.what.c_str()); ListView_SetItemText(lv, (int)k, 5, (LPSTR)e.note.c_str());
        if ((int)B.order[k] == keep) ListView_SetItemState(lv, (int)k, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    SendMessageA(lv, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(lv, nullptr, TRUE);
    char b[200];
    std::snprintf(b, sizeof b, "%zu entr%s, %zu different frequenc%s heard on the real receiver.", bk.size(), bk.size() == 1 ? "y" : "ies", bk.differentFrequencies(), bk.differentFrequencies() == 1 ? "y" : "ies");
    SetWindowTextA(H(G_SUM), b);
    std::string m; int n = 0; const auto ms = bk.milestones();
    for (auto& x : ms) { if (x.earned) ++n; }
    m = "Milestones (" + std::to_string(n) + " of " + std::to_string(ms.size()) + "):\r\n";
    for (auto& x : ms) m += std::string(x.earned ? "  [x] " : "  [ ] ") + x.name + " - " + x.how + "\r\n";
    SetWindowTextA(H(G_MILE), m.c_str());
}

void layout() {
    RECT rc; GetClientRect(B.self, &rc);
    const int m = S(10), W = (int)rc.right, Hh = (int)rc.bottom, bh = S(28);
    int x = m;
    auto btn = [&](int id, int w) { SetWindowPos(H(id), nullptr, x, m, w, bh, SWP_NOZORDER); x += w + S(6); };
    btn(G_LOG, S(220)); btn(G_LISTEN, S(110)); btn(G_DEL, S(100)); btn(G_CSV, S(130));
    SetWindowPos(H(G_SUM), nullptr, m, m + bh + S(4), W - 2 * m, S(20), SWP_NOZORDER);
    const int mileH = S(190), noteH = S(30), top = m + bh + S(28);
    SetWindowPos(H(G_LIST), nullptr, m, top, W - 2 * m, Hh - top - mileH - noteH - 3 * m, SWP_NOZORDER);
    const int ny = Hh - mileH - noteH - 2 * m;
    SetWindowPos(H(G_NOTEL), nullptr, m, ny + S(4), S(100), S(20), SWP_NOZORDER);
    SetWindowPos(H(G_NOTE), nullptr, m + S(104), ny, W - 2 * m - S(104) - S(110), S(26), SWP_NOZORDER);
    SetWindowPos(H(G_NOTESAVE), nullptr, W - m - S(104), ny, S(104), S(26), SWP_NOZORDER);
    SetWindowPos(H(G_MILE), nullptr, m, Hh - mileH - m, W - 2 * m, mileH, SWP_NOZORDER);
    const int lw = W - 2 * m - S(24);
    const int cw[kCols] = {S(125), S(110), S(55), S(85), S(160), 0};
    int used = 0; for (int c : cw) used += c;
    for (int c = 0; c < kCols; ++c) SendMessageA(H(G_LIST), LVM_SETCOLUMNWIDTH, c, c == 5 ? std::max(S(150), lw - used) : cw[c]);
}

void onSelect() {
    const int i = selIndex();
    SetWindowTextA(H(G_NOTE), i >= 0 && B.host.book ? B.host.book().entries()[(size_t)i].note.c_str() : "");
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CREATE: {
            B.self = h;
            auto mk = [&](const char* cls, const char* text, DWORD style, DWORD ex, int id) {
                HWND c = CreateWindowExA(ex, cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, h, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(c, WM_SETFONT, (WPARAM)B.font, TRUE);
                return c;
            };
            mk("BUTTON", "Log what I am hearing now", BS_PUSHBUTTON | WS_TABSTOP, 0, G_LOG);
            mk("BUTTON", "Listen again", BS_PUSHBUTTON | WS_TABSTOP, 0, G_LISTEN);
            mk("BUTTON", "Delete entry", BS_PUSHBUTTON | WS_TABSTOP, 0, G_DEL);
            mk("BUTTON", "Export to CSV...", BS_PUSHBUTTON | WS_TABSTOP, 0, G_CSV);
            mk("STATIC", "", 0, 0, G_SUM);
            HWND lv = mk(WC_LISTVIEWA, "", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP, WS_EX_CLIENTEDGE, G_LIST);
            ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            const char* cols[kCols] = {"When", "Frequency", "Mode", "Strength", "Band or service", "Your note"};
            for (int c = 0; c < kCols; ++c) { LVCOLUMNA col{}; col.mask = LVCF_TEXT | LVCF_WIDTH; col.pszText = (LPSTR)cols[c]; col.cx = 100; SendMessageA(lv, LVM_INSERTCOLUMNA, c, (LPARAM)&col); }
            mk("STATIC", "Your note:", 0, 0, G_NOTEL);
            mk("EDIT", "", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, G_NOTE);
            mk("BUTTON", "Save note", BS_PUSHBUTTON | WS_TABSTOP, 0, G_NOTESAVE);
            mk("EDIT", "", WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL, WS_EX_CLIENTEDGE, G_MILE);
            layout(); fill(-1);
            return 0;
        }
        case WM_SIZE: layout(); return 0;
        case WM_GETMINMAXINFO: { auto* mm = (MINMAXINFO*)l; mm->ptMinTrackSize.x = S(700); mm->ptMinTrackSize.y = S(520); return 0; }
        case WM_NOTIFY: {
            auto* nm = (NMHDR*)l;
            if (nm->idFrom == G_LIST) {
                if (nm->code == LVN_ITEMCHANGED && (((NMLISTVIEW*)l)->uChanged & LVIF_STATE)) onSelect();
                else if (nm->code == NM_DBLCLK) { const int i = selIndex(); if (i >= 0 && B.host.listen) { const LogEntry& e = B.host.book().entries()[(size_t)i]; B.host.listen(e.hz, e.mode); } }
                else if (nm->code == LVN_COLUMNCLICK) {
                    const int c = ((NMLISTVIEW*)l)->iSubItem;
                    if (c == B.sortCol) B.sortAsc = !B.sortAsc; else { B.sortCol = c; B.sortAsc = (c == 4 || c == 5 || c == 2); }
                    markSort(); fill();
                }
            }
            return 0;
        }
        case WM_COMMAND: {
            const int id = LOWORD(w), i = selIndex();
            if (id == G_LOG && B.host.logNow) { B.host.logNow(); fill(-1); }
            else if (id == G_LISTEN && i >= 0 && B.host.listen) { const LogEntry& e = B.host.book().entries()[(size_t)i]; B.host.listen(e.hz, e.mode); }
            else if (id == G_CSV && B.host.exportCsv) B.host.exportCsv();
            else if (id == G_DEL && i >= 0) {
                if (MessageBoxA(h, "Delete this entry from the logbook?", "Logbook", MB_YESNO | MB_ICONQUESTION) == IDYES) { B.host.book().remove((size_t)i); if (B.host.changed) B.host.changed(); fill(-1); }
            }
            else if (id == G_NOTESAVE && i >= 0) {
                char b[200] = {0}; GetWindowTextA(H(G_NOTE), b, sizeof b);
                B.host.book().setNote((size_t)i, b); if (B.host.changed) B.host.changed(); fill(i);
            }
            return 0;
        }
        case WM_CLOSE: DestroyWindow(h); return 0;
        case WM_DESTROY: B.self = nullptr; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

} // namespace

bool registerLogbookClass(HINSTANCE hi) {
    WNDCLASSA wc{};
    wc.lpfnWndProc = proc; wc.hInstance = hi; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.lpszClassName = kClass;
    return RegisterClassA(&wc) != 0;
}

void showLogbook(HWND owner, HINSTANCE hi, HFONT font, LogbookHost host) {
    B.host = std::move(host);
    if (B.self) { ShowWindow(B.self, SW_RESTORE); SetForegroundWindow(B.self); fill(); return; }
    B.font = font;
    HDC dc = GetDC(nullptr); B.dpi = GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(nullptr, dc);
    CreateWindowExA(0, kClass, "OpenRadio Lab - Logbook", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, S(860), S(680), owner, nullptr, hi, nullptr);
}

void logbookRefresh() { if (B.self) fill(); }

} // namespace orl
