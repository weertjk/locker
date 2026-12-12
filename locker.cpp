// language: C++, file: locker.cpp
#include <windows.h>
#include <gdiplus.h>
#include <urlmon.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "urlmon.lib")
#pragma comment(lib, "user32.lib")

static const wchar_t* PASSWORD = L"6767";
static const wchar_t* URL_SKULL = L"https://i.imgur.com/vHq1Z9d.png"; // Тестовая ссылка
static const wchar_t* URL_LOCK  = L"https://i.imgur.com/8Qz1Z9d.png"; // Тестовая ссылка

static Gdiplus::Image* g_imgSkull = nullptr;
static Gdiplus::Image* g_imgLock = nullptr;

enum Phase { PHASE_BOOT, PHASE_FLASH, PHASE_LOCK, PHASE_DONE };
static Phase g_phase = PHASE_BOOT;
static int g_tick = 0;
static HWND g_hwnd = nullptr, g_hEdit = nullptr, g_hOK = nullptr;
std::vector<std::wstring> g_errors;
int g_errorScroll = 0;

void GenerateErrors() {
    wchar_t buf[128];
    for (int i = 0; i < 30; i++) {
        int r = rand();
        swprintf_s(buf, L"oot error: 0x%08X", r);
        g_errors.push_back(buf);
    }
    g_errors.push_back(L"BOOTMGR is missing");
    g_errors.push_back(L"Press Ctrl+Alt+Del to restart");
}

void SetPhase(Phase p) {
    g_phase = p;
    g_tick = 0;
    bool showInput = (p == PHASE_LOCK);
    ShowWindow(g_hEdit, showInput ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hOK,   showInput ? SW_SHOW : SW_HIDE);
    if (p == PHASE_LOCK) SetFocus(g_hEdit);
    InvalidateRect(g_hwnd, nullptr, FALSE);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HBRUSH hBlack = nullptr, hRed = nullptr;
    switch (msg) {
    case WM_CREATE:
        g_hwnd = hwnd;
        hBlack = CreateSolidBrush(RGB(0, 0, 0));
        hRed   = CreateSolidBrush(RGB(180, 0, 0));
        g_hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_PASSWORD | ES_AUTOHSCROLL | ES_CENTER, 0, 0, 500, 30, hwnd, (HMENU)1002, GetModuleHandleW(nullptr), nullptr);
        g_hOK = CreateWindowW(L"BUTTON", L"Разблокировать", WS_CHILD | BS_DEFPUSHBUTTON, 0, 0, 500, 32, hwnd, (HMENU)1001, GetModuleHandleW(nullptr), nullptr);
        SetTimer(hwnd, 1, 50, nullptr);
        return 0;
    case WM_SIZE: {
        int w = LOWORD(lParam), h = HIWORD(lParam);
        int cx = w / 2, cy = h / 2;
        SetWindowPos(g_hEdit, nullptr, cx - 250, cy - 10, 500, 30, SWP_NOZORDER);
        SetWindowPos(g_hOK,   nullptr, cx - 250, cy + 30, 500, 32, SWP_NOZORDER);
        } return 0;
    case WM_TIMER:
        g_tick++;
        if (g_phase == PHASE_BOOT) {
            if (g_tick % 2 == 0 && g_errorScroll < (int)g_errors.size()) {
                g_errorScroll++;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            if (g_errorScroll >= (int)g_errors.size() && g_tick > (int)g_errors.size() * 2 + 30) {
                SetPhase(PHASE_FLASH);
            }
        } else if (g_phase == PHASE_FLASH) {
            if (g_tick >= 20) SetPhase(PHASE_LOCK);
        } else if (g_phase == PHASE_LOCK) {
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        if (g_phase == PHASE_BOOT) {
            FillRect(hdc, &rc, hBlack);
            SetBkMode(hdc, TRANSPARENT); SetTextColor(hdc, RGB(255, 255, 255));
            HFONT hFont = CreateFontW(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");
            HGDIOBJ oldFont = SelectObject(hdc, hFont);
            int y = 10; int maxLines = (rc.bottom - 20) / 22; int start = max(0, g_errorScroll - maxLines);
            for (int i = start; i < g_errorScroll && i < (int)g_errors.size(); i++) {
                TextOutW(hdc, 10, y, g_errors[i].c_str(), (int)g_errors[i].length()); y += 22;
            }
            SelectObject(hdc, oldFont); DeleteObject(hFont);
        } else if (g_phase == PHASE_FLASH) {
            FillRect(hdc, &rc, hRed);
            if (g_imgSkull) {
                Gdiplus::Graphics gfx(hdc); gfx.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                int iw = (int)g_imgSkull->GetWidth(), ih = (int)g_imgSkull->GetHeight();
                float scale = min((float)rc.right / iw, (float)rc.bottom / ih);
                int dw = (int)(iw * scale), dh = (int)(ih * scale);
                gfx.DrawImage(g_imgSkull, (rc.right - dw)/2, (rc.bottom - dh)/2, dw, dh);
            }
        } else if (g_phase == PHASE_LOCK) {
            FillRect(hdc, &rc, hRed);
            if (g_imgLock) {
                Gdiplus::Graphics gfx(hdc); gfx.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                gfx.DrawImage(g_imgLock, 0, 0, rc.right, rc.bottom);
            }
        }
        EndPaint(hwnd, &ps);
        } return 0;
    case WM_COMMAND:
        if (LOWORD(wParam) == 1001 && g_phase == PHASE_LOCK) {
            wchar_t buf[64] = {0}; GetWindowTextW(g_hEdit, buf, 64);
            if (wcscmp(buf, PASSWORD) == 0) {
                MessageBoxW(hwnd, L"Пароль верный. Система разблокирована.", L"Успех", MB_OK | MB_ICONINFORMATION);
                SetPhase(PHASE_DONE); DestroyWindow(hwnd);
            } else {
                MessageBoxW(hwnd, L"Неверный код!", L"Ошибка", MB_OK | MB_ICONERROR);
                SetWindowTextW(g_hEdit, L""); SetFocus(g_hEdit);
            }
        } return 0;
    case WM_CLOSE: DestroyWindow(hwnd); return 0;
    case WM_DESTROY:
        if (hBlack) DeleteObject(hBlack); if (hRed) DeleteObject(hRed);
        KillTimer(hwnd, 1); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    Gdiplus::GdiplusStartupInput gdiplusStartupInput; ULONG_PTR gdiplusToken;
    if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) != Gdiplus::Ok) return 1;
    
    // Скачиваем картинки во временную папку
    wchar_t pathSkull[MAX_PATH], pathLock[MAX_PATH];
    GetTempPathW(MAX_PATH, pathSkull); wcscat_s(pathSkull, L"skull.png");
    GetTempPathW(MAX_PATH, pathLock); wcscat_s(pathLock, L"lock.png");
    URLDownloadToFileW(nullptr, URL_SKULL, pathSkull, 0, nullptr);
    URLDownloadToFileW(nullptr, URL_LOCK, pathLock, 0, nullptr);

    g_imgSkull = Gdiplus::Image::FromFile(pathSkull);
    if (g_imgSkull && g_imgSkull->GetLastStatus() != Gdiplus::Ok) { delete g_imgSkull; g_imgSkull = nullptr; }
    g_imgLock = Gdiplus::Image::FromFile(pathLock);
    if (g_imgLock && g_imgLock->GetLastStatus() != Gdiplus::Ok) { delete g_imgLock; g_imgLock = nullptr; }

    GenerateErrors(); srand(GetTickCount());
    WNDCLASSW wc = {0}; wc.lpfnWndProc = WndProc; wc.hInstance = hInst; wc.lpszClassName = L"FullLockerClass"; wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.hbrBackground = nullptr;
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST, L"FullLockerClass", L"SYSTEM ERROR", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, SW_SHOW); UpdateWindow(hwnd); SetPhase(PHASE_BOOT);

    MSG msg; while (GetMessageW(&msg, nullptr, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    if (g_imgSkull) delete g_imgSkull; if (g_imgLock) delete g_imgLock;
    Gdiplus::GdiplusShutdown(gdiplusToken); return 0;
}
