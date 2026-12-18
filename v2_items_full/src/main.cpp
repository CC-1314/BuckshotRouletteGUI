#ifndef UNICODE
#define UNICODE
#endif
#include "GameEngine.h"
#include <windows.h>
#include <sstream>
#include <string>

namespace {
    constexpr int ID_BTN_DEALER = 201;
    constexpr int ID_BTN_SELF   = 202;
    constexpr int ID_BTN_NEW    = 203;
    constexpr int ID_BTN_ITEM   = 300;
    constexpr UINT_PTR TMR_AI   = 11;

    GameEngine g_eng;
    HBRUSH g_bgBrush = nullptr;
    HWND g_hInfo = nullptr;
    HWND g_hLog  = nullptr;
    HWND g_hItems[4]{};
    HWND g_hBtnD = nullptr;
    HWND g_hBtnS = nullptr;

    std::wstring toW(const std::string& s) {
        if (s.empty()) return L"";
        int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
        std::wstring ws(static_cast<size_t>(n), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &ws[0], n);
        if (!ws.empty() && ws.back() == L'\0') ws.pop_back();
        return ws;
    }

    void refreshV2(HWND hwnd) {
        const auto& p = g_eng.getPlayer();
        const auto& d = g_eng.getDealer();
        const auto& c = g_eng.getChamber();
        std::ostringstream oss;
        oss << "[V2 6\u9053\u5177\u591a\u6001\u5f15\u64ce] \u9636\u6bb5: "
            << (g_eng.getPhase() == TurnPhase::PlayerTurn ? "\u73a9\u5bb6\u56de\u5408" : (g_eng.getPhase() == TurnPhase::DealerTurn ? "\u5e84\u5bb6\u884c\u52a8\u4e2d" : "\u5df2\u7ed3\u675f"))
            << " | \u96be\u5ea6 Lv." << g_eng.getDifficulty() << "\n"
            << "\u73a9\u5bb6 HP " << p.getHp() << "/" << p.getMaxHp()
            << (p.isHandcuffed() ? " [\u88ab\u94b9]" : "") << (p.hasSawBoost() ? " [\u952f\u7ba1]" : "")
            << "  |  \u5e84\u5bb6 HP " << d.getHp() << "/" << d.getMaxHp()
            << (d.isHandcuffed() ? " [\u88ab\u94b9]" : "") << (d.hasSawBoost() ? " [\u952f\u7ba1]" : "") << "\n"
            << "\u5f39\u4ed3: " << c.remainingCount() << " \u53d1\uff08\u5b9e\u5f39 " << c.liveCount() << " / \u7a7a\u5305\u5f39 " << c.blankCount() << "\uff09";
        SetWindowTextW(g_hInfo, toW(oss.str()).c_str());

        BOOL act = (g_eng.getPhase() == TurnPhase::PlayerTurn) ? TRUE : FALSE;
        EnableWindow(g_hBtnD, act);
        EnableWindow(g_hBtnS, act);

        const auto& items = p.getItems();
        for (int i = 0; i < 4; ++i) {
            if (static_cast<size_t>(i) < items.size()) {
                SetWindowTextW(g_hItems[i], toW("\u9053\u5177" + std::to_string(i + 1) + ": " + itemTypeToString(items[static_cast<size_t>(i)])).c_str());
                EnableWindow(g_hItems[i], act);
            } else {
                SetWindowTextW(g_hItems[i], L"\u7a7a\u69fd");
                EnableWindow(g_hItems[i], FALSE);
            }
        }

        std::ostringstream logOss;
        for (const auto& line : g_eng.getLogs()) logOss << line << "\r\n";
        SetWindowTextW(g_hLog, toW(logOss.str()).c_str());
        int lines = static_cast<int>(SendMessageW(g_hLog, EM_GETLINECOUNT, 0, 0));
        SendMessageW(g_hLog, EM_LINESCROLL, 0, lines);

        if (g_eng.getPhase() == TurnPhase::DealerTurn) SetTimer(hwnd, TMR_AI, 450, nullptr);
        else KillTimer(hwnd, TMR_AI);
    }

    LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_CREATE:
                g_hInfo = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE, 18, 16, 700, 76, hwnd, nullptr, nullptr, nullptr);
                g_hBtnD = CreateWindowW(L"BUTTON", L"\u5411\u5e84\u5bb6\u5f00\u67aa", WS_CHILD | WS_VISIBLE, 18, 102, 145, 36, hwnd, reinterpret_cast<HMENU>(ID_BTN_DEALER), nullptr, nullptr);
                g_hBtnS = CreateWindowW(L"BUTTON", L"\u5411\u81ea\u5df1\u5f00\u67aa", WS_CHILD | WS_VISIBLE, 174, 102, 145, 36, hwnd, reinterpret_cast<HMENU>(ID_BTN_SELF), nullptr, nullptr);
                CreateWindowW(L"BUTTON", L"\u65b0\u5bf9\u5c40", WS_CHILD | WS_VISIBLE, 330, 102, 115, 36, hwnd, reinterpret_cast<HMENU>(ID_BTN_NEW), nullptr, nullptr);
                for (int i = 0; i < 4; ++i) {
                    g_hItems[i] = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE, 18 + i * 178, 148, 170, 34, hwnd, reinterpret_cast<HMENU>(ID_BTN_ITEM + i), nullptr, nullptr);
                }
                g_hLog = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY, 18, 194, 700, 290, hwnd, nullptr, nullptr, nullptr);
                refreshV2(hwnd);
                return 0;
            case WM_TIMER:
                if (wParam == TMR_AI) { KillTimer(hwnd, TMR_AI); g_eng.executeDealerStep(); refreshV2(hwnd); }
                return 0;
            case WM_COMMAND: {
                int id = LOWORD(wParam);
                if (id == ID_BTN_DEALER) { g_eng.playerShoot(TargetSide::Opponent); refreshV2(hwnd); }
                else if (id == ID_BTN_SELF) { g_eng.playerShoot(TargetSide::Self); refreshV2(hwnd); }
                else if (id == ID_BTN_NEW) { KillTimer(hwnd, TMR_AI); g_eng.startNewMatch(4, 2); refreshV2(hwnd); }
                else if (id >= ID_BTN_ITEM && id < ID_BTN_ITEM + 4) { g_eng.playerUseItem(static_cast<size_t>(id - ID_BTN_ITEM)); refreshV2(hwnd); }
                return 0;
            }
            case WM_DESTROY:
                KillTimer(hwnd, TMR_AI);
                if (g_bgBrush) DeleteObject(g_bgBrush);
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProcW(hwnd, msg, wParam, lParam);
        }
    }
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    g_bgBrush = CreateSolidBrush(RGB(214, 228, 236));
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"BuckshotV2Class";
    wc.hbrBackground = g_bgBrush;
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowW(L"BuckshotV2Class", L"\u6076\u9b54\u8f6e\u76d8\u8d4c [V2 \u9053\u5177\u5f15\u64ce\u7248 - \u51b7\u9752\u7070\u754c\u9762]", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 750, 540, nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, nCmdShow);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
int WINAPI WinMain(HINSTANCE hI, HINSTANCE hP, LPSTR, int nC) { return wWinMain(hI, hP, GetCommandLineW(), nC); }