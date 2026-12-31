// 線形補間（Lerp）のサンプルプログラム
// 描画には Windows 標準の GDI+ だけを使用しているので、追加ライブラリは不要。
//
// 計算式は Lerp.h、それを使った例は DrawXxxPanel 関数を参照。

#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>

#include <chrono>
#include <cmath>
#include <cwchar>

#include "Lerp.h"

#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

namespace
{
    // ---- 画面（この仮想サイズで描き、ウィンドウの大きさに合わせて拡大縮小する） ----
    constexpr float kCanvasW = 1120.0f;
    constexpr float kCanvasH = 730.0f;

    // ---- 時間 ----
    constexpr float kDuration = 2.0f;      // 開始位置から終了位置までの移動時間（秒）
    constexpr float kMinElapsed = -0.5f;   // t が 0～1 の範囲外になる様子も見せるため、
    constexpr float kMaxElapsed = 2.5f;    // 前後に 0.5 秒ずつ余分に動かす
    constexpr float kFrameTime = 1.0f / 60.0f;

    // ---- t を操作するスライダー ----
    constexpr float kSliderLeft = 80.0f;
    constexpr float kSliderRight = 1040.0f;
    constexpr float kSliderY = 640.0f;

    // ---- 色 ----
    const Color kBackground(255, 24, 27, 36);
    const Color kPanel(255, 36, 41, 54);
    const Color kLine(255, 95, 104, 128);
    const Color kText(255, 232, 236, 244);
    const Color kSubText(255, 165, 174, 196);
    const Color kBlue(255, 82, 156, 255);
    const Color kOrange(255, 255, 160, 64);
    const Color kGreen(255, 88, 214, 141);
    const Color kRed(255, 255, 96, 96);

    // ---- 状態 ----
    float g_elapsed = 0.0f;     // 経過時間（秒）
    bool g_paused = false;
    bool g_clamp = true;        // t を 0～1 に制限するか
    bool g_dragging = false;
    std::chrono::steady_clock::time_point g_lastTime;

    // ==== 描画の補助関数 ====

    void Text(Graphics& g, float x, float y, float size, const Color& color, const wchar_t* format, ...)
    {
        wchar_t buffer[256];
        va_list args;
        va_start(args, format);
        _vsnwprintf_s(buffer, _TRUNCATE, format, args);
        va_end(args);

        Font font(L"Yu Gothic UI", size, FontStyleRegular, UnitPixel);
        SolidBrush brush(color);
        g.DrawString(buffer, -1, &font, PointF(x, y), &brush);
    }

    void Line(Graphics& g, float x1, float y1, float x2, float y2, const Color& color, float width = 2.0f)
    {
        Pen pen(color, width);
        g.DrawLine(&pen, x1, y1, x2, y2);
    }

    void Circle(Graphics& g, float x, float y, float radius, const Color& color)
    {
        SolidBrush brush(color);
        g.FillEllipse(&brush, x - radius, y - radius, radius * 2.0f, radius * 2.0f);
    }

    void Box(Graphics& g, float x, float y, float w, float h, const Color& color)
    {
        SolidBrush brush(color);
        g.FillRectangle(&brush, x, y, w, h);
    }

    void Panel(Graphics& g, float x, float y, const wchar_t* title)
    {
        Box(g, x, y, 530.0f, 250.0f, kPanel);
        Text(g, x + 14.0f, y + 10.0f, 18.0f, kText, L"%s", title);
    }

    // ==== 1. 基本式と計算例 ====

    void DrawBasicPanel(Graphics& g, float ox, float oy, float t)
    {
        Panel(g, ox, oy, L"1. 基本式  A = 10, B = 30");

        const float a = 10.0f;
        const float b = 30.0f;
        const float value = Lerp(a, b, t);

        // 数直線。値を画面の x 座標に変換するのにも Lerp が使える。
        const float left = ox + 115.0f;
        const float right = ox + 415.0f;
        const float y = oy + 145.0f;

        Line(g, ox + 20.0f, y, ox + 510.0f, y, kLine);
        Line(g, left, y, right, y, kBlue, 4.0f);

        const float samples[] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };
        for (float s : samples)
        {
            const float x = Lerp(left, right, s);
            Line(g, x, y - 8.0f, x, y + 8.0f, kText);
            Text(g, x - 13.0f, y + 12.0f, 17.0f, kText, L"%.0f", Lerp(a, b, s));
            Text(g, x - 24.0f, y + 36.0f, 13.0f, kSubText, L"t=%.2f", s);
        }

        const float x = Lerp(left, right, t);
        Circle(g, x, y, 11.0f, kOrange);
        Text(g, x - 22.0f, y - 42.0f, 20.0f, kOrange, L"%.1f", value);

        Text(g, ox + 14.0f, oy + 45.0f, 18.0f, kSubText,
            L"%.0f + (%.0f - %.0f) × %.2f = %.2f", a, b, a, t, value);
        Text(g, ox + 14.0f, oy + 216.0f, 14.0f, kSubText, L"t = 0 で A、t = 1 で B、t = 0.5 でちょうど中間");
    }

    // ==== 2. 2点の座標から求める ====

    void DrawPointsPanel(Graphics& g, float ox, float oy, float rawT)
    {
        Panel(g, ox, oy, L"2. 2点の座標から y を求める");

        const float x1 = 2.0f, y1 = 1.0f;
        const float x2 = 8.0f, y2 = 4.0f;

        // x を左から右へ動かし、対応する y を求める
        // （外挿を見せるため、ここでは常にクランプ前の t を使う）
        const float x = Lerp(x1, x2, rawT);
        const float y = LerpFromPoints(x1, y1, x2, y2, x);
        const bool inside = (x >= x1 && x <= x2);

        // グラフの座標 → 画面の座標
        const float left = ox + 40.0f, right = ox + 340.0f;
        const float bottom = oy + 220.0f, top = oy + 55.0f;
        auto sx = [&](float gx) { return Lerp(left, right, gx / 10.0f); };
        auto sy = [&](float gy) { return Lerp(bottom, top, gy / 5.0f); };

        Line(g, left, bottom, right, bottom, kLine);
        Line(g, left, bottom, left, top, kLine);
        Text(g, right + 4.0f, bottom - 12.0f, 15.0f, kSubText, L"x");
        Text(g, left - 18.0f, top - 6.0f, 15.0f, kSubText, L"y");

        // 2点の外側（外挿）は破線、内側（補間）は実線
        Pen dashed(kLine, 2.0f);
        dashed.SetDashStyle(DashStyleDash);
        g.DrawLine(&dashed, sx(0.0f), sy(LerpFromPoints(x1, y1, x2, y2, 0.0f)),
            sx(10.0f), sy(LerpFromPoints(x1, y1, x2, y2, 10.0f)));
        Line(g, sx(x1), sy(y1), sx(x2), sy(y2), kBlue, 4.0f);

        const Color color = inside ? kOrange : kRed;
        Pen guide(color, 1.0f);
        guide.SetDashStyle(DashStyleDot);
        g.DrawLine(&guide, sx(x), bottom, sx(x), sy(y));
        g.DrawLine(&guide, left, sy(y), sx(x), sy(y));

        Circle(g, sx(x1), sy(y1), 6.0f, kText);
        Circle(g, sx(x2), sy(y2), 6.0f, kText);
        Text(g, sx(x1) - 10.0f, sy(y1) + 8.0f, 14.0f, kText, L"(2, 1)");
        Text(g, sx(x2) - 10.0f, sy(y2) + 8.0f, 14.0f, kText, L"(8, 4)");
        Circle(g, sx(x), sy(y), 9.0f, color);

        const float tx = ox + 370.0f;
        Text(g, tx, oy + 60.0f, 18.0f, kText, L"x = %.2f", x);
        Text(g, tx, oy + 88.0f, 18.0f, kText, L"t = %.2f", (x - x1) / (x2 - x1));
        Text(g, tx, oy + 116.0f, 18.0f, color, L"y = %.2f", y);
        Text(g, tx, oy + 156.0f, 20.0f, color, L"%s", inside ? L"補間" : L"外挿");
        Text(g, tx, oy + 184.0f, 13.0f, kSubText, L"%s", inside ? L"x は2点の間" : L"x は2点の範囲外");
    }

    // ==== 3. 移動：一定速度と、徐々に近づく動きの違い ====

    // 毎フレーム「現在値」を新しい開始値にして Lerp したときの位置。
    // 実際のゲームでは current を変数として持ち、1フレームに1回だけ更新する。
    // ここではスライダーで時間を戻せるように、先頭から計算し直している。
    float ChasePosition(float start, float end, float elapsed)
    {
        float current = start;
        const int frames = static_cast<int>(elapsed / kFrameTime + 0.5f);
        for (int i = 0; i < frames; ++i)
        {
            current = Lerp(current, end, 0.05f);
        }
        return current;
    }

    void DrawMovePanel(Graphics& g, float ox, float oy, float t)
    {
        Panel(g, ox, oy, L"3. 移動への応用（薄い丸は 0.2 秒ごとの位置）");

        const float start = ox + 110.0f;
        const float end = ox + 420.0f;
        const float laneA = oy + 100.0f;
        const float laneB = oy + 190.0f;

        Line(g, start, oy + 78.0f, start, oy + 212.0f, kLine);
        Line(g, end, oy + 78.0f, end, oy + 212.0f, kLine);
        Text(g, start - 14.0f, oy + 216.0f, 14.0f, kSubText, L"開始");
        Text(g, end - 14.0f, oy + 216.0f, 14.0f, kSubText, L"終了");

        // 残像。間隔が等しければ一定速度で動いている。
        for (int i = 0; i <= 10; ++i)
        {
            const float time = 0.2f * static_cast<float>(i);
            if (time > g_elapsed + 0.0001f) break;
            Circle(g, Lerp(start, end, time / kDuration), laneA, 7.0f, Color(80, 88, 214, 141));
            Circle(g, ChasePosition(start, end, time), laneB, 7.0f, Color(80, 255, 160, 64));
        }

        // (A) 毎回、開始位置と終了位置から計算する → 一定速度
        Text(g, ox + 14.0f, oy + 48.0f, 14.0f, kGreen, L"Lerp(開始, 終了, 経過時間 / 移動時間) … 一定速度");
        Circle(g, Lerp(start, end, t), laneA, 13.0f, kGreen);

        // (B) 現在値を新しい開始値にする → 徐々に近づく
        Text(g, ox + 14.0f, oy + 138.0f, 14.0f, kOrange, L"現在 = Lerp(現在, 終了, 0.05) を毎フレーム … 徐々に近づく");
        Circle(g, ChasePosition(start, end, g_elapsed), laneB, 13.0f, kOrange);
    }

    // ==== 4. UI のゲージと色 ====

    BYTE LerpByte(BYTE a, BYTE b, float t)
    {
        const float value = Lerp(static_cast<float>(a), static_cast<float>(b), t);
        // t が範囲外だと 0～255 からはみ出すことがあるので、色として使う前に制限する
        return static_cast<BYTE>(Clamp01(value / 255.0f) * 255.0f + 0.5f);
    }

    Color LerpColor(const Color& a, const Color& b, float t)
    {
        return Color(255,
            LerpByte(a.GetR(), b.GetR(), t),
            LerpByte(a.GetG(), b.GetG(), t),
            LerpByte(a.GetB(), b.GetB(), t));
    }

    void DrawUiPanel(Graphics& g, float ox, float oy, float t)
    {
        Panel(g, ox, oy, L"4. UI ゲージと色への応用");

        // ゲージ
        const float x = ox + 70.0f, y = oy + 80.0f, w = 340.0f, h = 30.0f;
        const float width = Lerp(0.0f, w, t);
        Text(g, ox + 14.0f, oy + 48.0f, 14.0f, kSubText, L"ゲージ : Lerp(0, 100, t) = %.0f", Lerp(0.0f, 100.0f, t));
        Box(g, x, y, w, h, kBackground);
        if (width > 0.0f) Box(g, x, y, width, h, kGreen);
        if (width > w) Box(g, x + w, y, width - w, h, kRed);                 // 枠からはみ出した部分
        if (width < 0.0f) Box(g, x + width, y, -width, h, kRed);
        Pen border(kText, 2.0f);
        g.DrawRectangle(&border, x, y, w, h);

        // 色（R, G, B をそれぞれ補間する）
        const Color from(255, 40, 90, 230);
        const Color to(255, 250, 120, 40);
        const Color now = LerpColor(from, to, t);
        const float cy = oy + 160.0f;
        Text(g, ox + 14.0f, oy + 128.0f, 14.0f, kSubText, L"色 : R, G, B をそれぞれ Lerp = (%d, %d, %d)",
            now.GetR(), now.GetG(), now.GetB());
        Box(g, ox + 70.0f, cy, 70.0f, 50.0f, from);
        Box(g, ox + 170.0f, cy, 140.0f, 50.0f, now);
        Box(g, ox + 340.0f, cy, 70.0f, 50.0f, to);
        Text(g, ox + 98.0f, cy + 54.0f, 14.0f, kSubText, L"A");
        Text(g, ox + 212.0f, cy + 54.0f, 14.0f, kSubText, L"補間結果");
        Text(g, ox + 368.0f, cy + 54.0f, 14.0f, kSubText, L"B");
    }

    // ==== スライダー ====

    void DrawSlider(Graphics& g, float rawT, float t)
    {
        auto toX = [](float elapsed)
        {
            return Lerp(kSliderLeft, kSliderRight, (elapsed - kMinElapsed) / (kMaxElapsed - kMinElapsed));
        };

        Line(g, kSliderLeft, kSliderY, kSliderRight, kSliderY, kLine, 6.0f);
        Line(g, toX(0.0f), kSliderY, toX(kDuration), kSliderY, kBlue, 6.0f);
        Text(g, toX(0.0f) - 18.0f, kSliderY + 14.0f, 14.0f, kSubText, L"t = 0");
        Text(g, toX(kDuration) - 18.0f, kSliderY + 14.0f, 14.0f, kSubText, L"t = 1");
        Circle(g, toX(g_elapsed), kSliderY, 11.0f, kText);

        Text(g, 440.0f, kSliderY + 14.0f, 16.0f, kText, L"経過 %.2f 秒 / %.0f 秒 = %.2f → t = %.2f",
            g_elapsed, kDuration, rawT, t);
        Text(g, 20.0f, 692.0f, 16.0f, kSubText,
            L"[Space] %s   [←][→] / ドラッグ : t を動かす   [C] クランプ : %s   [R] 最初から   [Esc] 終了",
            g_paused ? L"再生" : L"一時停止", g_clamp ? L"ON（t を 0～1 に制限）" : L"OFF（範囲外も計算）");
    }

    void DrawScene(Graphics& g)
    {
        // 経過時間 / 移動時間 を補間の割合 t として使う
        const float rawT = g_elapsed / kDuration;
        const float t = g_clamp ? Clamp01(rawT) : rawT;

        Text(g, 18.0f, 14.0f, 28.0f, kText, L"線形補間（Lerp）");
        Text(g, 290.0f, 20.0f, 22.0f, kOrange, L"結果 = A + (B - A) × t");

        DrawBasicPanel(g, 20.0f, 65.0f, t);
        DrawPointsPanel(g, 570.0f, 65.0f, rawT);
        DrawMovePanel(g, 20.0f, 335.0f, t);
        DrawUiPanel(g, 570.0f, 335.0f, t);
        DrawSlider(g, rawT, t);
    }

    // ==== ウィンドウ ====

    // 仮想サイズの画面を、縦横比を保ってウィンドウ中央に収めるための変換
    struct View { float scale, offsetX, offsetY; };

    View GetView(HWND hwnd)
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        const float w = static_cast<float>(rc.right);
        const float h = static_cast<float>(rc.bottom);
        const float scale = (w / kCanvasW < h / kCanvasH) ? w / kCanvasW : h / kCanvasH;
        return { scale, (w - kCanvasW * scale) * 0.5f, (h - kCanvasH * scale) * 0.5f };
    }

    void SetElapsed(float elapsed)
    {
        if (elapsed < kMinElapsed) elapsed = kMinElapsed;
        if (elapsed > kMaxElapsed) elapsed = kMaxElapsed;
        g_elapsed = elapsed;
    }

    void SetElapsedFromMouse(HWND hwnd, LPARAM lParam)
    {
        const View view = GetView(hwnd);
        const float x = (static_cast<float>(GET_X_LPARAM(lParam)) - view.offsetX) / view.scale;
        SetElapsed(Lerp(kMinElapsed, kMaxElapsed, (x - kSliderLeft) / (kSliderRight - kSliderLeft)));
    }

    void Update()
    {
        const auto now = std::chrono::steady_clock::now();
        const float delta = std::chrono::duration<float>(now - g_lastTime).count();
        g_lastTime = now;

        if (g_paused || g_dragging) return;

        g_elapsed += delta;
        if (g_elapsed > kMaxElapsed)
        {
            g_elapsed = kMinElapsed;    // 最後まで動いたら繰り返す
        }
    }

    void Paint(HWND hwnd)
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);

        if (rc.right > 0 && rc.bottom > 0)
        {
            // ちらつき防止のため、裏画面に描いてから一度に転送する
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP bitmap = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            HGDIOBJ oldBitmap = SelectObject(memDC, bitmap);
            {
                Graphics g(memDC);
                g.SetSmoothingMode(SmoothingModeAntiAlias);
                g.SetTextRenderingHint(TextRenderingHintAntiAlias);
                g.Clear(kBackground);

                const View view = GetView(hwnd);
                g.TranslateTransform(view.offsetX, view.offsetY);
                g.ScaleTransform(view.scale, view.scale);
                DrawScene(g);
            }
            BitBlt(hdc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, SRCCOPY);
            SelectObject(memDC, oldBitmap);
            DeleteObject(bitmap);
            DeleteDC(memDC);
        }
        EndPaint(hwnd, &ps);
    }

    LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        switch (message)
        {
        case WM_TIMER:
            Update();
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;

        case WM_KEYDOWN:
            switch (wParam)
            {
            case VK_SPACE:
                if ((lParam & (1 << 30)) == 0) g_paused = !g_paused;    // 押しっぱなしの連続入力は無視
                break;
            case 'C':
                if ((lParam & (1 << 30)) == 0) g_clamp = !g_clamp;
                break;
            case 'R':
                g_elapsed = 0.0f;
                break;
            case VK_LEFT:
                g_paused = true;
                SetElapsed(g_elapsed - kDuration * 0.01f);
                break;
            case VK_RIGHT:
                g_paused = true;
                SetElapsed(g_elapsed + kDuration * 0.01f);
                break;
            case VK_ESCAPE:
                DestroyWindow(hwnd);
                break;
            }
            return 0;

        case WM_LBUTTONDOWN:
        {
            const View view = GetView(hwnd);
            const float y = (static_cast<float>(GET_Y_LPARAM(lParam)) - view.offsetY) / view.scale;
            if (std::fabs(y - kSliderY) < 20.0f)
            {
                g_dragging = true;
                g_paused = true;
                SetCapture(hwnd);
                SetElapsedFromMouse(hwnd, lParam);
            }
            return 0;
        }

        case WM_MOUSEMOVE:
            if (g_dragging) SetElapsedFromMouse(hwnd, lParam);
            return 0;

        case WM_LBUTTONUP:
            if (g_dragging) ReleaseCapture();
            return 0;

        case WM_CAPTURECHANGED:
            g_dragging = false;
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT:
            Paint(hwnd);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int showCommand)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    GdiplusStartupInput gdiplusInput;
    ULONG_PTR gdiplusToken = 0;
    if (GdiplusStartup(&gdiplusToken, &gdiplusInput, nullptr) != Ok) return 1;

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"LerpSampleWindow";
    RegisterClassW(&wc);

    const UINT dpi = GetDpiForSystem();
    RECT rc = { 0, 0, MulDiv(static_cast<int>(kCanvasW), dpi, 96), MulDiv(static_cast<int>(kCanvasH), dpi, 96) };
    AdjustWindowRectExForDpi(&rc, WS_OVERLAPPEDWINDOW, FALSE, 0, dpi);

    // 画面に収まらない場合は作業領域の大きさに合わせる
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    if (width > work.right - work.left) width = work.right - work.left;
    if (height > work.bottom - work.top) height = work.bottom - work.top;

    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"線形補間（Lerp）サンプル", WS_OVERLAPPEDWINDOW,
        work.left + (work.right - work.left - width) / 2, work.top + (work.bottom - work.top - height) / 2,
        width, height, nullptr, nullptr, instance, nullptr);

    int result = 1;
    if (hwnd != nullptr)
    {
        g_lastTime = std::chrono::steady_clock::now();
        SetTimer(hwnd, 1, 15, nullptr);
        ShowWindow(hwnd, showCommand);

        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0)
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        result = static_cast<int>(msg.wParam);
    }

    GdiplusShutdown(gdiplusToken);
    return result;
}
