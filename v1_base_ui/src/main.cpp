#ifndef UNICODE
#define UNICODE
#endif
#include "Chamber.h"
#include "Combatant.h"
#include <windows.h>
#include <sstream>
#include <string>
#include <vector>

namespace {
    constexpr int ID_SHOOT_DEALER = 101;
    constexpr int ID_SHOOT_SELF   = 102;
    constexpr int ID_NEW_MATCH    = 103;

    Player g_player("\u73a9\u5bb6", 4);
    Dealer g_dealer("\u5e84\u5bb6", 4);
    Chamber g_chamber;
    TurnPhase g_phase = TurnPhase::PlayerTurn;
    std::vector<std::string> g_logs;

    HWND g_hStatus = nullptr;
    HWND g_hLog = nullptr;

    std::wstring toW(const std::string& s) {
        if (s.empty()) return L"";
        int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
        std::wstring ws(static_cast<size_t>(n), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &ws[0], n);
        if (!ws.empty() && ws.back() == L'\0') ws.pop_back();
        return ws;
    }

    void pushLog(const std::string& line) {
        g_logs.push_back(line);
    }

    void startRound() {
        g_player.reset(4);
        g_dealer.reset(4);
        g_logs.clear();
        g_phase = TurnPhase::PlayerTurn;
        g_chamber.reload(2, 3);
        g_player.addItem(ItemType::Magnifier);
        pushLog("[V1 \u57fa\u7840\u5bf9\u5c40\u5f00\u59cb] \u5f39\u4ed3\u88c5\u586b 5 \u53d1\uff08\u5b9e\u5f39 2 / \u7a7a\u5305\u5f39 3\uff09\u3002");
    }

    void refreshV1() {
        std::ostringstream oss;
        oss << "\u9636\u6bb5: "
            << (g_phase == TurnPhase::PlayerTurn ? "\u73a9\u5bb6\u56de\u5408" : (g_phase == TurnPhase::DealerTurn ? "\u5e84\u5bb6\u56de\u5408" : "\u7ed3\u675f")) << "\n"
            << "\u73a9\u5bb6 HP: " << g_player.getHp() << "/" << g_player.getMaxHp()
            << "  |  \u5e84\u5bb6 HP: " << g_dealer.getHp() << "/" << g_dealer.getMaxHp() << "\n"
            << "\u5f39\u4ed3\u5269\u4f59: " << g_chamber.remainingCount() << " \u53d1";
        SetWindowTextW(g_hStatus, toW(oss.str()).c_str());

        std::ostringstream logOss;
        for (const auto& l : g_logs) logOss << l << "\r\n";
        SetWindowTextW(g_hLog, toW(logOss.str()).c_str());
    }

    void doShot(bool playerShooting, bool selfTarget) {
        if (g_phase == TurnPhase::RoundOver) return;
        if (g_chamber.isEmpty()) g_chamber.reload(2, 2);
        ShellType t = ShellType::Blank;
        g_chamber.fireFront(t);
        Combatant& victim = playerShooting
            ? (selfTarget ? static_cast<Combatant&>(g_player) : static_cast<Combatant&>(g_dealer))
            : (selfTarget ? static_cast<Combatant&>(g_dealer) : static_cast<Combatant&>(g_player));
        if (t == ShellType::Live) {
            victim.takeDamage(1);
            pushLog("\u3010\u5b9e\u5f39\u3011" + victim.getName() + " \u53d7\u5230 1 \u70b9\u4f24\u5bb3\uff08\u5269\u4f59 " + std::to_string(victim.getHp()) + "\uff09\u3002");
        } else {
            pushLog("\u3010\u7a7a\u5305\u5f39\u3011" + victim.getName() + " \u672a\u53d7\u4f24\u5bb3\u3002");
        }
        if (!g_player.isAlive() || !g_dealer.isAlive()) {
            g_phase = TurnPhase::RoundOver;
            pushLog(g_player.isAlive() ? "\u5bf9\u5c40\u7ed3\u675f\uff1a\u73a9\u5bb6\u80dc" : "\u5bf9\u5c40\u7ed3\u675f\uff1a\u5e84\u5bb6\u80dc");
        } else {
            g_phase = (g_phase == TurnPhase::PlayerTurn) ? TurnPhase::DealerTurn : TurnPhase::PlayerTurn;
            if (g_phase == TurnPhase::DealerTurn) {
                doShot(false, false);
            }
        }
    }

    LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_CREATE:
                startRound();
                g_hStatus = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE, 20, 16, 620, 74, hwnd, nullptr, nullptr, nullptr);
                CreateWindowW(L"BUTTON", L"\u5411\u5e84\u5bb6\u5f00\u67aa", WS_CHILD | WS_VISIBLE, 20, 102, 140, 36, hwnd, reinterpret_cast<HMENU>(ID_SHOOT_DEALER), nullptr, nullptr);
                CreateWindowW(L"BUTTON", L"\u5411\u81ea\u5df1\u5f00\u67aa", WS_CHILD | WS_VISIBLE, 172, 102, 140, 36, hwnd, reinterpret_cast<HMENU>(ID_SHOOT_SELF), nullptr, nullptr);
                CreateWindowW(L"BUTTON", L"\u65b0\u5bf9\u5c40", WS_CHILD | WS_VISIBLE, 324, 102, 120, 36, hwnd, reinterpret_cast<HMENU>(ID_NEW_MATCH), nullptr, nullptr);
                g_hLog = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY, 20, 152, 620, 260, hwnd, nullptr, nullptr, nullptr);
                refreshV1();
                return 0;
            case WM_COMMAND:
                if (LOWORD(wParam) == ID_SHOOT_DEALER && g_phase == TurnPhase::PlayerTurn) { doShot(true, false); refreshV1(); }
                else if (LOWORD(wParam) == ID_SHOOT_SELF && g_phase == TurnPhase::PlayerTurn) { doShot(true, true); refreshV1(); }
                else if (LOWORD(wParam) == ID_NEW_MATCH) { startRound(); refreshV1(); }
                return 0;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProcW(hwnd, msg, wParam, lParam);
        }
    }
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"BuckshotV1Class";
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowW(L"BuckshotV1Class", L"\u6076\u9b54\u8f6e\u76d8\u8d4c [V1 \u57fa\u7840\u7248 - \u6d45\u7070\u63a7\u4ef6]", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 680, 470, nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, nCmdShow);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
int WINAPI WinMain(HINSTANCE hI, HINSTANCE hP, LPSTR, int nC) { return wWinMain(hI, hP, GetCommandLineW(), nC); }