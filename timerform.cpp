#include <windows.h>

#include <codecvt>
#include <fstream>
#include <locale>
#include <string>
#include <vector>

class TimerForm {
    HWND Hwnd = nullptr;
    HWND Label = nullptr;
    int Width = 500, Height = 300;
    int MinW = 400, MaxW = 800, StepW = 40, DirW = 1;
    int MinH = 250, MaxH = 500, StepH = 25, DirH = 1;
    UINT IntervalW = 700, IntervalH = 1100, IntervalT = 1500;
    std::vector<std::wstring> Titles;
    size_t TitleIndex = 0;
    std::wofstream Log;
    DWORD Start = 0;

    enum { TIMER_WIDTH = 1, TIMER_HEIGHT = 2, TIMER_TITLE = 3 };

    static LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
        TimerForm* self = reinterpret_cast<TimerForm*>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            self = static_cast<TimerForm*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        if (self) return self->Handle(h, msg, wp, lp);
        return DefWindowProcW(h, msg, wp, lp);
    }

    void Write(const std::wstring& s) {
        wchar_t t[32];
        DWORD ms = GetTickCount() - Start;
        wsprintfW(t, L"[%3u.%u c] ", ms / 1000, (ms % 1000) / 100);
        Log << t << s << std::endl;
    }

    void UpdateLabel() {
        wchar_t buf[256];
        wsprintfW(buf, L"Ширина: %d px\nВисота: %d px\nЗаголовок: %s\n\nТаймери: ширина %u мс, висота %u мс, заголовок %u мс",
                  Width, Height, Titles[TitleIndex].c_str(), IntervalW, IntervalH, IntervalT);
        SetWindowTextW(Label, buf);
        MoveWindow(Label, 20, 20, Width - 60, Height - 80, TRUE);
    }

    LRESULT Handle(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_CREATE:
            Label = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE, 20, 20, 400, 200, h, nullptr, nullptr, nullptr);
            SendMessageW(Label, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
            SetTimer(h, TIMER_WIDTH, IntervalW, nullptr);
            SetTimer(h, TIMER_HEIGHT, IntervalH, nullptr);
            SetTimer(h, TIMER_TITLE, IntervalT, nullptr);
            return 0;
        case WM_TIMER:
            if (wp == TIMER_WIDTH) {
                Width += DirW * StepW;
                if (Width >= MaxW || Width <= MinW) DirW = -DirW;
                SetWindowPos(h, nullptr, 0, 0, Width, Height, SWP_NOMOVE | SWP_NOZORDER);
                Write(L"Таймер 1: ширина = " + std::to_wstring(Width));
            } else if (wp == TIMER_HEIGHT) {
                Height += DirH * StepH;
                if (Height >= MaxH || Height <= MinH) DirH = -DirH;
                SetWindowPos(h, nullptr, 0, 0, Width, Height, SWP_NOMOVE | SWP_NOZORDER);
                Write(L"Таймер 2: висота = " + std::to_wstring(Height));
            } else if (wp == TIMER_TITLE) {
                TitleIndex = (TitleIndex + 1) % Titles.size();
                SetWindowTextW(h, Titles[TitleIndex].c_str());
                Write(L"Таймер 3: заголовок = \"" + Titles[TitleIndex] + L"\"");
            }
            UpdateLabel();
            return 0;
        case WM_DESTROY:
            KillTimer(h, TIMER_WIDTH);
            KillTimer(h, TIMER_HEIGHT);
            KillTimer(h, TIMER_TITLE);
            Write(L"Форму закрито");
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(h, msg, wp, lp);
    }

public:
    bool Load(const char* file) {
        std::wifstream in(file);
        in.imbue(std::locale(std::locale(), new std::codecvt_utf8<wchar_t>));
        if (!in) return false;
        in >> IntervalW >> IntervalH >> IntervalT;
        in >> MinW >> MaxW >> StepW >> MinH >> MaxH >> StepH;
        std::wstring line;
        std::getline(in, line);
        while (std::getline(in, line))
            if (!line.empty()) Titles.push_back(line);
        if (Titles.empty()) Titles.push_back(L"Form");
        Width = MinW;
        Height = MinH;
        return true;
    }

    bool Create(HINSTANCE inst) {
        Log.open("output.txt");
        Log.imbue(std::locale(std::locale(), new std::codecvt_utf8<wchar_t>));
        Start = GetTickCount();
        Write(L"Старт: ширина " + std::to_wstring(Width) + L", висота " + std::to_wstring(Height) +
              L", заголовків у списку: " + std::to_wstring(Titles.size()));

        WNDCLASSW wc = {};
        wc.lpfnWndProc = WndProc;
        wc.hInstance = inst;
        wc.lpszClassName = L"TimerFormClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassW(&wc);
        Hwnd = CreateWindowW(L"TimerFormClass", Titles[0].c_str(), WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                             100, 100, Width, Height, nullptr, nullptr, inst, this);
        if (!Hwnd) return false;
        UpdateLabel();
        return true;
    }
};

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    TimerForm form;
    if (!form.Load("input.txt")) {
        MessageBoxW(nullptr, L"Не вдалося відкрити input.txt", L"Помилка", MB_ICONERROR);
        return 1;
    }
    if (!form.Create(inst)) return 1;
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
