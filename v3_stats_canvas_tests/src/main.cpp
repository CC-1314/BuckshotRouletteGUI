#ifndef UNICODE
#define UNICODE
#endif

#include "GameEngine.h"
#include <windows.h>
#include <algorithm>
#include <string>
#include <sstream>

namespace {
    constexpr int ID_BTN_SHOOT_DEALER = 1001;
    constexpr int ID_BTN_SHOOT_SELF   = 1002;
    constexpr int ID_BTN_NEW_MATCH    = 1003;
    constexpr int ID_BTN_STATS        = 1004;
    constexpr int ID_BTN_ITEM_BASE    = 1100;

    constexpr int ID_MENU_NEW_MATCH   = 2001;
    constexpr int ID_MENU_DIFF_1      = 2002;
    constexpr int ID_MENU_DIFF_2      = 2003;
    constexpr int ID_MENU_DIFF_3      = 2004;
    constexpr int ID_MENU_STATS       = 2005;
    constexpr int ID_MENU_EXPORT      = 2006;
    constexpr int ID_MENU_RESET_STATS = 2007;

    constexpr UINT_PTR TIMER_DEALER   = 1;
    constexpr UINT_PTR TIMER_FLASH    = 2;

    GameEngine g_engine;
    HFONT g_hFontBody = nullptr;
    HFONT g_hFontBold = nullptr;
    HBRUSH g_hMainBgBrush = nullptr;

    HWND g_hGrpAction  = nullptr;
    HWND g_hGrpLog     = nullptr;
    HWND g_hTurnBadge  = nullptr;
    HWND g_hItemHint   = nullptr;
    HWND g_hLogBox     = nullptr;

    HWND g_hShootDealer = nullptr;
    HWND g_hShootSelf   = nullptr;
    HWND g_hNewMatch    = nullptr;
    HWND g_hStatsBtn    = nullptr;
    HWND g_hItemBtns[4] = {nullptr, nullptr, nullptr, nullptr};

    int g_flashTicks = 0;

    std::wstring utf8ToWide(const std::string& str) {
        if (str.empty()) return L"";
        int len = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
        if (len <= 0) return L"";
        std::wstring wstr(static_cast<size_t>(len), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &wstr[0], len);
        if (!wstr.empty() && wstr.back() == L'\0') {
            wstr.pop_back();
        }
        return wstr;
    }

    void drawWText(HDC hdc, int x, int y, const std::wstring& text) {
        if (!text.empty()) {
            TextOutW(hdc, x, y, text.c_str(), static_cast<int>(text.size()));
        }
    }

    void applyFont(HWND hwnd, HFONT hFont) {
        if (hwnd && hFont) {
            SendMessageW(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
        }
    }

    void triggerShotFlash(HWND hwnd) {
        g_flashTicks = 4;
        SetTimer(hwnd, TIMER_FLASH, 70, nullptr);
    }

    void drawHpBlocks(HDC hdc, int x, int y, int hp, int maxHp, COLORREF activeColor) {
        const int blockW = 24;
        const int blockH = 16;
        const int gap = 6;
        for (int i = 0; i < maxHp; ++i) {
            RECT r{x + i * (blockW + gap), y, x + i * (blockW + gap) + blockW, y + blockH};
            HBRUSH fillBr = CreateSolidBrush(i < hp ? activeColor : RGB(42, 48, 58));
            HPEN pen = CreatePen(PS_SOLID, 1, RGB(120, 132, 152));
            HGDIOBJ oldBr = SelectObject(hdc, fillBr);
            HGDIOBJ oldPen = SelectObject(hdc, pen);
            Rectangle(hdc, r.left, r.top, r.right, r.bottom);
            SelectObject(hdc, oldBr);
            SelectObject(hdc, oldPen);
            DeleteObject(fillBr);
            DeleteObject(pen);
        }
    }

    void drawDemonPortrait(HDC hdc, int cx, int cy, bool hurtOrLost) {
        COLORREF skinColor = hurtOrLost ? RGB(175, 58, 62) : RGB(196, 74, 74);
        COLORREF hornColor = RGB(224, 186, 104);

        HBRUSH hornBr = CreateSolidBrush(hornColor);
        HPEN darkPen = CreatePen(PS_SOLID, 2, RGB(28, 22, 24));
        HGDIOBJ oldBr = SelectObject(hdc, hornBr);
        HGDIOBJ oldPen = SelectObject(hdc, darkPen);

        POINT leftHorn[3] = {{cx - 24, cy - 18}, {cx - 38, cy - 42}, {cx - 10, cy - 26}};
        POINT rightHorn[3] = {{cx + 24, cy - 18}, {cx + 38, cy - 42}, {cx + 10, cy - 26}};
        Polygon(hdc, leftHorn, 3);
        Polygon(hdc, rightHorn, 3);

        HBRUSH headBr = CreateSolidBrush(skinColor);
        SelectObject(hdc, headBr);
        Ellipse(hdc, cx - 28, cy - 24, cx + 28, cy + 28);

        HBRUSH eyeBr = CreateSolidBrush(hurtOrLost ? RGB(255, 225, 120) : RGB(255, 245, 210));
        SelectObject(hdc, eyeBr);
        Ellipse(hdc, cx - 14, cy - 6, cx - 4, cy + 4);
        Ellipse(hdc, cx + 4, cy - 6, cx + 14, cy + 4);

        if (hurtOrLost) {
            MoveToEx(hdc, cx - 10, cy + 15, nullptr);
            LineTo(hdc, cx, cy + 10);
            LineTo(hdc, cx + 10, cy + 15);
        } else {
            MoveToEx(hdc, cx - 11, cy + 12, nullptr);
            LineTo(hdc, cx, cy + 17);
            LineTo(hdc, cx + 11, cy + 12);
        }

        SelectObject(hdc, oldBr);
        SelectObject(hdc, oldPen);
        DeleteObject(hornBr);
        DeleteObject(headBr);
        DeleteObject(eyeBr);
        DeleteObject(darkPen);
    }

    void renderArenaCanvas(HWND hwnd, HDC hdc) {
        RECT client{};
        GetClientRect(hwnd, &client);

        const int canvasLeft = 20;
        const int canvasTop = 58;
        const int canvasRight = client.right - 20;
        const int canvasBottom = 318;
        const int w = canvasRight - canvasLeft;
        const int h = canvasBottom - canvasTop;
        if (w <= 20 || h <= 20) return;

        HDC memDc = CreateCompatibleDC(hdc);
        HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
        HGDIOBJ oldBmp = SelectObject(memDc, memBmp);

        int shakeX = (g_flashTicks > 0) ? ((g_flashTicks % 2 == 0) ? 4 : -4) : 0;
        COLORREF bgCol = RGB(28, 33, 41);
        if (g_flashTicks > 0) {
            const auto& shot = g_engine.getLastShotFeedback();
            bgCol = shot.isLive ? RGB(68, 28, 32) : RGB(28, 52, 42);
        }

        RECT localRect{0, 0, w, h};
        HBRUSH bgBr = CreateSolidBrush(bgCol);
        FillRect(memDc, &localRect, bgBr);
        DeleteObject(bgBr);

        HPEN borderPen = CreatePen(PS_SOLID, 2, (g_flashTicks > 0) ? RGB(230, 168, 50) : RGB(62, 72, 88));
        HGDIOBJ oldPen = SelectObject(memDc, borderPen);
        HGDIOBJ oldBr = SelectObject(memDc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(memDc, 0, 0, w, h);

        SetBkMode(memDc, TRANSPARENT);
        HGDIOBJ oldFont = SelectObject(memDc, g_hFontBold ? g_hFontBold : GetStockObject(DEFAULT_GUI_FONT));

        const auto& dealer = g_engine.getDealer();
        const auto& player = g_engine.getPlayer();
        const auto& chamber = g_engine.getChamber();

        drawDemonPortrait(memDc, 64 + shakeX, 58, !dealer.isAlive() || dealer.getHp() <= 1);

        SetTextColor(memDc, RGB(238, 242, 248));
        std::wstring dealerTitle = L"庄家 [恶魔庄家]  HP: " + std::to_wstring(dealer.getHp()) +
                                   L"/" + std::to_wstring(dealer.getMaxHp());
        drawWText(memDc, 108 + shakeX, 24, dealerTitle);
        drawHpBlocks(memDc, 108 + shakeX, 52, dealer.getHp(), dealer.getMaxHp(), RGB(224, 82, 82));

        SelectObject(memDc, g_hFontBody ? g_hFontBody : GetStockObject(DEFAULT_GUI_FONT));
        std::wstring dealerStatus;
        if (dealer.isHandcuffed()) dealerStatus += L"[被手铐限制] ";
        if (dealer.hasSawBoost()) dealerStatus += L"[锯管增伤 x2] ";
        dealerStatus += L"手牌: " + std::to_wstring(dealer.getItems().size()) + L" 张";
        SetTextColor(memDc, RGB(214, 182, 106));
        drawWText(memDc, 108 + shakeX, 76, dealerStatus);

        RECT midBox{24, 106, w - 24, 178};
        HBRUSH midBr = CreateSolidBrush(RGB(21, 25, 31));
        SelectObject(memDc, midBr);
        Rectangle(memDc, midBox.left, midBox.top, midBox.right, midBox.bottom);
        DeleteObject(midBr);

        SelectObject(memDc, g_hFontBold ? g_hFontBold : GetStockObject(DEFAULT_GUI_FONT));
        SetTextColor(memDc, RGB(245, 196, 81));
        std::wstring chamberSummary = L"弹仓剩余 " + std::to_wstring(chamber.remainingCount()) +
                                      L" 发  |  实弹: " + std::to_wstring(chamber.liveCount()) +
                                      L"  |  空包弹: " + std::to_wstring(chamber.blankCount());
        drawWText(memDc, 38, 114, chamberSummary);

        int totalSlots = std::max(0, chamber.remainingCount());
        for (int i = 0; i < totalSlots && i < 10; ++i) {
            int sx = 38 + i * 32;
            int sy = 142;
            RECT slot{sx, sy, sx + 24, sy + 24};
            HBRUSH sBr = CreateSolidBrush(RGB(52, 60, 74));
            SelectObject(memDc, sBr);
            Rectangle(memDc, slot.left, slot.top, slot.right, slot.bottom);
            DeleteObject(sBr);

            SetTextColor(memDc, RGB(220, 226, 236));
            const wchar_t* mark = (i == 0) ? L"▶" : L"•";
            TextOutW(memDc, sx + 6, sy + 3, mark, 1);
        }

        const auto& shot = g_engine.getLastShotFeedback();
        SetTextColor(memDc, shot.active ? (shot.isLive ? RGB(245, 98, 98) : RGB(86, 212, 142)) : RGB(170, 180, 196));
        std::wstring feedbackText;
        if (!g_engine.getWinnerText().empty()) {
            feedbackText = utf8ToWide(g_engine.getWinnerText());
        } else if (shot.active) {
            std::wstring who = shot.aimedAtPlayer ? L"玩家" : L"庄家";
            if (shot.isLive) {
                feedbackText = L"命中 " + who + L"：实弹 -" + std::to_wstring(shot.damageDealt) + L" HP";
            } else {
                feedbackText = L"瞄准 " + who + L"：空包弹（无伤害）";
            }
        } else {
            feedbackText = L"等待开枪或使用道具...";
        }
        drawWText(memDc, 375, 144, feedbackText);

        SelectObject(memDc, g_hFontBold ? g_hFontBold : GetStockObject(DEFAULT_GUI_FONT));
        SetTextColor(memDc, RGB(238, 242, 248));
        std::wstring playerTitle = L"玩家 [人类玩家]  HP: " + std::to_wstring(player.getHp()) +
                                   L"/" + std::to_wstring(player.getMaxHp());
        drawWText(memDc, 28 + shakeX, 192, playerTitle);
        drawHpBlocks(memDc, 28 + shakeX, 220, player.getHp(), player.getMaxHp(), RGB(59, 178, 115));

        SelectObject(memDc, g_hFontBody ? g_hFontBody : GetStockObject(DEFAULT_GUI_FONT));
        std::wstring playerStatus;
        if (player.isHandcuffed()) playerStatus += L"[被手铐限制] ";
        if (player.hasSawBoost()) playerStatus += L"[锯管增伤 x2] ";
        playerStatus += L"手牌: " + std::to_wstring(player.getItems().size()) + L"/4";
        SetTextColor(memDc, RGB(130, 205, 168));
        drawWText(memDc, 28 + shakeX, 244, playerStatus);

        BitBlt(hdc, canvasLeft, canvasTop, w, h, memDc, 0, 0, SRCCOPY);

        SelectObject(memDc, oldFont);
        SelectObject(memDc, oldBr);
        SelectObject(memDc, oldPen);
        DeleteObject(borderPen);
        SelectObject(memDc, oldBmp);
        DeleteObject(memBmp);
        DeleteDC(memDc);
    }

    void refreshUI(HWND hwnd) {
        const auto& player = g_engine.getPlayer();
        TurnPhase phase = g_engine.getPhase();

        std::wstring badge = L"阶段: ";
        if (phase == TurnPhase::PlayerTurn) {
            badge += L"玩家回合";
        } else if (phase == TurnPhase::DealerTurn) {
            badge += L"庄家思考/行动中...";
        } else {
            badge += L"对局已结束";
        }
        badge += L"   |   难度: Lv." + std::to_wstring(g_engine.getDifficulty()) +
                 L"   |   战绩: " + std::to_wstring(g_engine.getStats().playerWins) + L"胜 / " +
                 std::to_wstring(g_engine.getStats().totalMatches) + L"场";
        SetWindowTextW(g_hTurnBadge, badge.c_str());

        bool canAct = (phase == TurnPhase::PlayerTurn && g_flashTicks == 0);
        EnableWindow(g_hShootDealer, canAct ? TRUE : FALSE);
        EnableWindow(g_hShootSelf, canAct ? TRUE : FALSE);

        const auto& items = player.getItems();
        std::wstring firstHint = L"提示：向自己开出空包弹可获得额外行动机会；点击道具按钮使用道具。";
        for (int i = 0; i < 4; ++i) {
            if (static_cast<size_t>(i) < items.size()) {
                ItemType t = items[static_cast<size_t>(i)];
                std::wstring itemNameW = utf8ToWide(itemTypeToString(t));
                std::wstring label = L"槽" + std::to_wstring(i + 1) + L": " + itemNameW;
                SetWindowTextW(g_hItemBtns[i], label.c_str());
                EnableWindow(g_hItemBtns[i], canAct ? TRUE : FALSE);
                if (i == 0) {
                    firstHint = L"道具说明（槽1 " + itemNameW + L"）：" + utf8ToWide(g_engine.getItemDescription(t));
                }
            } else {
                std::wstring emptyLabel = L"槽" + std::to_wstring(i + 1) + L": [空]";
                SetWindowTextW(g_hItemBtns[i], emptyLabel.c_str());
                EnableWindow(g_hItemBtns[i], FALSE);
            }
        }
        SetWindowTextW(g_hItemHint, firstHint.c_str());

        std::ostringstream logOss;
        for (const auto& line : g_engine.getLogs()) {
            logOss << line << "\r\n";
        }
        SetWindowTextW(g_hLogBox, utf8ToWide(logOss.str()).c_str());
        int lineCount = static_cast<int>(SendMessageW(g_hLogBox, EM_GETLINECOUNT, 0, 0));
        SendMessageW(g_hLogBox, EM_LINESCROLL, 0, lineCount);

        RECT arenaRect{20, 58, 810, 318};
        InvalidateRect(hwnd, &arenaRect, FALSE);

        if (phase == TurnPhase::DealerTurn && g_flashTicks == 0) {
            SetTimer(hwnd, TIMER_DEALER, 550, nullptr);
        } else {
            KillTimer(hwnd, TIMER_DEALER);
        }
    }

    void showStatsDialog(HWND hwnd) {
        std::string summary = g_engine.getStatsManager().buildSummaryText();
        MessageBoxW(hwnd, utf8ToWide(summary).c_str(), L"历史战绩与对局记录", MB_OK | MB_ICONINFORMATION);
    }

    LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_CREATE: {
                g_hFontBody = CreateFontW(
                    -15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
                g_hFontBold = CreateFontW(
                    -16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");

                HMENU hMenuBar = CreateMenu();
                HMENU hGameMenu = CreatePopupMenu();
                AppendMenuW(hGameMenu, MF_STRING, ID_MENU_NEW_MATCH, L"新对局");
                AppendMenuW(hGameMenu, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(hGameMenu, MF_STRING, ID_MENU_DIFF_1, L"难度 Lv.1");
                AppendMenuW(hGameMenu, MF_STRING, ID_MENU_DIFF_2, L"难度 Lv.2");
                AppendMenuW(hGameMenu, MF_STRING, ID_MENU_DIFF_3, L"难度 Lv.3");
                AppendMenuW(hGameMenu, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(hGameMenu, MF_STRING, ID_MENU_STATS, L"查看战绩与记录");
                AppendMenuW(hGameMenu, MF_STRING, ID_MENU_EXPORT, L"导出战报文本");
                AppendMenuW(hGameMenu, MF_STRING, ID_MENU_RESET_STATS, L"清空历史战绩");
                AppendMenuW(hMenuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(hGameMenu), L"对局(&G)");
                SetMenu(hwnd, hMenuBar);

                g_hTurnBadge = CreateWindowW(
                    L"STATIC", L"",
                    WS_CHILD | WS_VISIBLE | SS_LEFT,
                    20, 16, 540, 30,
                    hwnd, nullptr, nullptr, nullptr);

                g_hNewMatch = CreateWindowW(
                    L"BUTTON", L"新对局",
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    575, 14, 100, 34,
                    hwnd, reinterpret_cast<HMENU>(ID_BTN_NEW_MATCH), nullptr, nullptr);

                g_hStatsBtn = CreateWindowW(
                    L"BUTTON", L"战绩明细",
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    685, 14, 115, 34,
                    hwnd, reinterpret_cast<HMENU>(ID_BTN_STATS), nullptr, nullptr);

                g_hGrpAction = CreateWindowW(
                    L"BUTTON", L"行动与道具区",
                    WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                    20, 328, 780, 128,
                    hwnd, nullptr, nullptr, nullptr);

                g_hShootDealer = CreateWindowW(
                    L"BUTTON", L"向庄家开枪",
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    36, 354, 150, 42,
                    hwnd, reinterpret_cast<HMENU>(ID_BTN_SHOOT_DEALER), nullptr, nullptr);

                g_hShootSelf = CreateWindowW(
                    L"BUTTON", L"向自己开枪",
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    198, 354, 150, 42,
                    hwnd, reinterpret_cast<HMENU>(ID_BTN_SHOOT_SELF), nullptr, nullptr);

                for (int i = 0; i < 4; ++i) {
                    g_hItemBtns[i] = CreateWindowW(
                        L"BUTTON", L"",
                        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                        364 + i * 106, 354, 100, 42,
                        hwnd, reinterpret_cast<HMENU>(ID_BTN_ITEM_BASE + i), nullptr, nullptr);
                }

                g_hItemHint = CreateWindowW(
                    L"STATIC", L"",
                    WS_CHILD | WS_VISIBLE | SS_LEFT,
                    36, 406, 748, 36,
                    hwnd, nullptr, nullptr, nullptr);

                g_hGrpLog = CreateWindowW(
                    L"BUTTON", L"战局日志",
                    WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                    20, 464, 780, 166,
                    hwnd, nullptr, nullptr, nullptr);

                g_hLogBox = CreateWindowW(
                    L"EDIT", L"",
                    WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                    34, 488, 752, 130,
                    hwnd, nullptr, nullptr, nullptr);

                applyFont(g_hTurnBadge, g_hFontBold);
                applyFont(g_hNewMatch, g_hFontBody);
                applyFont(g_hStatsBtn, g_hFontBody);
                applyFont(g_hGrpAction, g_hFontBold);
                applyFont(g_hShootDealer, g_hFontBold);
                applyFont(g_hShootSelf, g_hFontBold);
                for (int i = 0; i < 4; ++i) {
                    applyFont(g_hItemBtns[i], g_hFontBody);
                }
                applyFont(g_hItemHint, g_hFontBody);
                applyFont(g_hGrpLog, g_hFontBold);
                applyFont(g_hLogBox, g_hFontBody);

                refreshUI(hwnd);
                return 0;
            }
            case WM_PAINT: {
                PAINTSTRUCT ps{};
                HDC hdc = BeginPaint(hwnd, &ps);
                renderArenaCanvas(hwnd, hdc);
                EndPaint(hwnd, &ps);
                return 0;
            }
            case WM_TIMER: {
                if (wParam == TIMER_FLASH) {
                    --g_flashTicks;
                    if (g_flashTicks <= 0) {
                        g_flashTicks = 0;
                        KillTimer(hwnd, TIMER_FLASH);
                    }
                    refreshUI(hwnd);
                } else if (wParam == TIMER_DEALER) {
                    KillTimer(hwnd, TIMER_DEALER);
                    g_engine.executeDealerStep();
                    triggerShotFlash(hwnd);
                    refreshUI(hwnd);
                }
                return 0;
            }
            case WM_COMMAND: {
                int id = LOWORD(wParam);
                if (id == ID_BTN_SHOOT_DEALER) {
                    if (g_engine.playerShoot(TargetSide::Opponent)) {
                        triggerShotFlash(hwnd);
                    }
                    refreshUI(hwnd);
                } else if (id == ID_BTN_SHOOT_SELF) {
                    if (g_engine.playerShoot(TargetSide::Self)) {
                        triggerShotFlash(hwnd);
                    }
                    refreshUI(hwnd);
                } else if (id == ID_BTN_NEW_MATCH || id == ID_MENU_NEW_MATCH) {
                    KillTimer(hwnd, TIMER_DEALER);
                    KillTimer(hwnd, TIMER_FLASH);
                    g_flashTicks = 0;
                    g_engine.startNewMatch(4, g_engine.getDifficulty());
                    refreshUI(hwnd);
                } else if (id == ID_MENU_DIFF_1) {
                    KillTimer(hwnd, TIMER_DEALER);
                    g_flashTicks = 0;
                    g_engine.startNewMatch(4, 1);
                    refreshUI(hwnd);
                } else if (id == ID_MENU_DIFF_2) {
                    KillTimer(hwnd, TIMER_DEALER);
                    g_flashTicks = 0;
                    g_engine.startNewMatch(4, 2);
                    refreshUI(hwnd);
                } else if (id == ID_MENU_DIFF_3) {
                    KillTimer(hwnd, TIMER_DEALER);
                    g_flashTicks = 0;
                    g_engine.startNewMatch(4, 3);
                    refreshUI(hwnd);
                } else if (id == ID_BTN_STATS || id == ID_MENU_STATS) {
                    showStatsDialog(hwnd);
                } else if (id == ID_MENU_EXPORT) {
                    bool ok = g_engine.exportStatsReport();
                    MessageBoxW(hwnd,
                                ok ? L"已导出战绩报告至 battle_report.txt" : L"导出失败，请检查目录写入权限。",
                                L"导出战报",
                                MB_OK | (ok ? MB_ICONINFORMATION : MB_ICONWARNING));
                } else if (id == ID_MENU_RESET_STATS) {
                    int ret = MessageBoxW(hwnd, L"确定要清空所有历史战绩与对局记录吗？",
                                          L"确认清空", MB_YESNO | MB_ICONQUESTION);
                    if (ret == IDYES) {
                        g_engine.resetStats();
                        refreshUI(hwnd);
                    }
                } else if (id >= ID_BTN_ITEM_BASE && id < ID_BTN_ITEM_BASE + 4) {
                    size_t idx = static_cast<size_t>(id - ID_BTN_ITEM_BASE);
                    g_engine.playerUseItem(idx);
                    refreshUI(hwnd);
                }
                return 0;
            }
            case WM_DESTROY: {
                KillTimer(hwnd, TIMER_DEALER);
                KillTimer(hwnd, TIMER_FLASH);
                if (g_hFontBody) {
                    DeleteObject(g_hFontBody);
                    g_hFontBody = nullptr;
                }
                if (g_hFontBold) {
                    DeleteObject(g_hFontBold);
                    g_hFontBold = nullptr;
                }
                if (g_hMainBgBrush) {
                    DeleteObject(g_hMainBgBrush);
                    g_hMainBgBrush = nullptr;
                }
                PostQuitMessage(0);
                return 0;
            }
            default:
                return DefWindowProcW(hwnd, msg, wParam, lParam);
        }
    }
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"BuckshotRouletteWindowClass";

    g_hMainBgBrush = CreateSolidBrush(RGB(22, 26, 33));

    WNDCLASSW wc{};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = g_hMainBgBrush;

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"\u6076\u9b54\u8f6e\u76d8\u8d4c [V3 \u6218\u7ee9\u753b\u5e03\u5b8c\u6574\u7248]",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 830, 680,
        nullptr, nullptr, hInstance, nullptr);

    if (hwnd == nullptr) {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)lpCmdLine;
    return wWinMain(hInstance, hPrevInstance, GetCommandLineW(), nCmdShow);
}