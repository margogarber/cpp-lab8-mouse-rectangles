#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>

#include <string>
#include <vector>

namespace
{

const int IDM_UNDO   = 101;
const int IDM_CANCEL = 102;
const int IDM_CLEAR  = 103;
const int IDM_EXIT   = 104;
const int IDM_ABOUT  = 105;

const wchar_t kClassName[] = L"Lab8RectanglesWindow";
const wchar_t kTitle[]     = L"ЛР8 — Варіант 4 — Гарбєр М.О.";

const COLORREF kPalette[] = {
    RGB(220, 50, 47),  RGB(38, 139, 210), RGB(133, 153, 0),  RGB(203, 75, 22),
    RGB(108, 113, 196), RGB(42, 161, 152), RGB(211, 54, 130), RGB(181, 137, 0),
};
const int kPaletteSize = sizeof(kPalette) / sizeof(kPalette[0]);

struct Shape
{
    RECT rc;
    int  color;
};

HINSTANCE          g_inst = nullptr;
std::vector<Shape> g_shapes;
bool               g_pending = false;
POINT              g_first{};
POINT              g_cursor{};
bool               g_cursorInside = false;
bool               g_tracking = false;
std::wstring       g_lastAction = L"Очікується перше натискання правої кнопки миші";
HFONT              g_font = nullptr;
HFONT              g_smallFont = nullptr;
int                g_dpi = 96;

int S(int v)
{
    return MulDiv(v, g_dpi, 96);
}

HFONT MakeFont(int pt, int weight)
{
    return CreateFontW(-MulDiv(pt, g_dpi, 72), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
}

std::wstring Pt(POINT p)
{
    return L"(" + std::to_wstring(p.x) + L", " + std::to_wstring(p.y) + L")";
}

std::wstring RectText(const RECT& r)
{
    return Pt(POINT{ r.left, r.top }) + L" – " + Pt(POINT{ r.right, r.bottom }) + L", " +
           std::to_wstring(r.right - r.left) + L" × " + std::to_wstring(r.bottom - r.top);
}

RECT Normalize(POINT a, POINT b)
{
    RECT r;
    r.left   = a.x < b.x ? a.x : b.x;
    r.top    = a.y < b.y ? a.y : b.y;
    r.right  = a.x < b.x ? b.x : a.x;
    r.bottom = a.y < b.y ? b.y : a.y;
    return r;
}

int StatusHeight()
{
    return S(54);
}

RECT DrawArea(HWND hWnd)
{
    RECT rc;
    GetClientRect(hWnd, &rc);
    rc.bottom -= StatusHeight();
    if (rc.bottom < rc.top) rc.bottom = rc.top;
    return rc;
}

void UpdateMenu(HWND hWnd)
{
    HMENU menu = GetMenu(hWnd);
    EnableMenuItem(menu, IDM_UNDO, MF_BYCOMMAND | (g_shapes.empty() ? MF_GRAYED : MF_ENABLED));
    EnableMenuItem(menu, IDM_CANCEL, MF_BYCOMMAND | (g_pending ? MF_ENABLED : MF_GRAYED));
    EnableMenuItem(menu, IDM_CLEAR, MF_BYCOMMAND | (g_shapes.empty() && !g_pending ? MF_GRAYED : MF_ENABLED));
}

void Changed(HWND hWnd)
{
    UpdateMenu(hWnd);
    InvalidateRect(hWnd, nullptr, FALSE);
}

void DrawCross(HDC hdc, POINT p, COLORREF color)
{
    HPEN pen = CreatePen(PS_SOLID, S(2), color);
    HGDIOBJ old = SelectObject(hdc, pen);
    int d = S(8);
    MoveToEx(hdc, p.x - d, p.y, nullptr);
    LineTo(hdc, p.x + d + 1, p.y);
    MoveToEx(hdc, p.x, p.y - d, nullptr);
    LineTo(hdc, p.x, p.y + d + 1);
    SelectObject(hdc, old);
    DeleteObject(pen);
}

void DrawShapes(HDC hdc, const RECT& area)
{
    HRGN clip = CreateRectRgnIndirect(&area);
    SelectClipRgn(hdc, clip);

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, g_smallFont);
    for (size_t i = 0; i < g_shapes.size(); ++i)
    {
        const Shape& s = g_shapes[i];
        COLORREF c = kPalette[s.color];
        HPEN pen = CreatePen(PS_SOLID, S(2), c);
        HGDIOBJ oldPen = SelectObject(hdc, pen);
        HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Rectangle(hdc, s.rc.left, s.rc.top, s.rc.right + 1, s.rc.bottom + 1);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(pen);

        std::wstring label = L"#" + std::to_wstring(i + 1);
        SetTextColor(hdc, c);
        TextOutW(hdc, s.rc.left + S(4), s.rc.top + S(2), label.c_str(), (int)label.size());
    }

    if (g_pending)
    {
        DrawCross(hdc, g_first, RGB(0, 0, 0));
        std::wstring label = L"1-й кут " + Pt(g_first);
        SetTextColor(hdc, RGB(0, 0, 0));
        TextOutW(hdc, g_first.x + S(10), g_first.y - S(20), label.c_str(), (int)label.size());

        if (g_cursorInside)
        {
            RECT r = Normalize(g_first, g_cursor);
            HPEN pen = CreatePen(PS_DOT, 1, RGB(90, 90, 90));
            HGDIOBJ oldPen = SelectObject(hdc, pen);
            HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, r.left, r.top, r.right + 1, r.bottom + 1);
            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(pen);
        }
    }

    SelectClipRgn(hdc, nullptr);
    DeleteObject(clip);
}

void DrawHelp(HDC hdc, const RECT& area)
{
    const wchar_t* text = L"ПКМ — верхній лівий кут, ще раз ПКМ — нижній правий кут.   "
                          L"Esc — скасувати незавершений, Ctrl+Z — видалити останній, Delete — очистити.";
    RECT r = area;
    r.left += S(8);
    r.top += S(6);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(120, 120, 120));
    SelectObject(hdc, g_smallFont);
    DrawTextW(hdc, text, -1, &r, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);
}

void DrawStatus(HDC hdc, const RECT& client)
{
    RECT bar = client;
    bar.top = client.bottom - StatusHeight();
    HBRUSH bg = CreateSolidBrush(RGB(240, 240, 240));
    FillRect(hdc, &bar, bg);
    DeleteObject(bg);

    HPEN pen = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    MoveToEx(hdc, bar.left, bar.top, nullptr);
    LineTo(hdc, bar.right, bar.top);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);

    std::wstring line1 = L"Курсор: " + (g_cursorInside ? Pt(g_cursor) : std::wstring(L"поза областю малювання")) +
                         L"    Прямокутників: " + std::to_wstring(g_shapes.size()) + L"    Очікується: " +
                         (g_pending ? L"нижній правий кут (2-ге натискання ПКМ)" : L"верхній лівий кут (1-ше натискання ПКМ)");

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(0, 0, 0));
    SelectObject(hdc, g_font);
    RECT r1 = bar;
    r1.left += S(8);
    r1.right -= S(8);
    r1.top += S(5);
    r1.bottom = r1.top + S(22);
    DrawTextW(hdc, line1.c_str(), -1, &r1, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

    RECT r2 = r1;
    r2.top = r1.bottom + S(1);
    r2.bottom = bar.bottom;
    SetTextColor(hdc, RGB(60, 60, 60));
    DrawTextW(hdc, g_lastAction.c_str(), -1, &r2, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
}

void OnPaint(HWND hWnd)
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);

    RECT client;
    GetClientRect(hWnd, &client);
    int w = client.right - client.left;
    int h = client.bottom - client.top;
    if (w > 0 && h > 0)
    {
        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
        HGDIOBJ oldBmp = SelectObject(mem, bmp);
        HGDIOBJ oldFont = SelectObject(mem, g_font);

        FillRect(mem, &client, (HBRUSH)GetStockObject(WHITE_BRUSH));
        RECT area = DrawArea(hWnd);
        DrawHelp(mem, area);
        DrawShapes(mem, area);
        DrawStatus(mem, client);

        BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldFont);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
        DeleteDC(mem);
    }

    EndPaint(hWnd, &ps);
}

bool InArea(HWND hWnd, POINT p)
{
    RECT area = DrawArea(hWnd);
    return PtInRect(&area, p) != FALSE;
}

void OnRightButton(HWND hWnd, POINT p)
{
    if (!InArea(hWnd, p)) return;

    if (!g_pending)
    {
        g_first = p;
        g_pending = true;
        g_lastAction = L"Зафіксовано верхній лівий кут " + Pt(p) + L" — натисніть ПКМ у точці нижнього правого кута";
    }
    else
    {
        g_pending = false;
        if (p.x == g_first.x || p.y == g_first.y)
        {
            g_lastAction = L"Прямокутник не створено: нульова ширина або висота (" + Pt(g_first) + L" – " + Pt(p) + L")";
        }
        else
        {
            Shape s;
            s.rc = Normalize(g_first, p);
            s.color = (int)(g_shapes.size() % kPaletteSize);
            g_shapes.push_back(s);
            bool swapped = p.x < g_first.x || p.y < g_first.y;
            g_lastAction = L"Додано прямокутник #" + std::to_wstring(g_shapes.size()) + L": " + RectText(s.rc) +
                           (swapped ? L" (кути впорядковано)" : L"");
        }
    }
    Changed(hWnd);
}

void Undo(HWND hWnd)
{
    if (g_shapes.empty())
    {
        g_lastAction = L"Немає прямокутників для видалення";
    }
    else
    {
        g_lastAction = L"Видалено прямокутник #" + std::to_wstring(g_shapes.size()) + L": " + RectText(g_shapes.back().rc);
        g_shapes.pop_back();
    }
    Changed(hWnd);
}

void CancelPending(HWND hWnd)
{
    if (!g_pending) return;
    g_pending = false;
    g_lastAction = L"Побудову скасовано, перший кут " + Pt(g_first) + L" скинуто";
    Changed(hWnd);
}

void ClearAll(HWND hWnd)
{
    size_t n = g_shapes.size();
    g_shapes.clear();
    g_pending = false;
    g_lastAction = L"Малюнок очищено, видалено прямокутників: " + std::to_wstring(n);
    Changed(hWnd);
}

HMENU BuildMenu()
{
    HMENU file = CreatePopupMenu();
    AppendMenuW(file, MF_STRING, IDM_CLEAR, L"Очистити\tDelete");
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, IDM_EXIT, L"Вихід\tAlt+F4");

    HMENU edit = CreatePopupMenu();
    AppendMenuW(edit, MF_STRING, IDM_UNDO, L"Видалити останній\tCtrl+Z");
    AppendMenuW(edit, MF_STRING, IDM_CANCEL, L"Скасувати незавершений\tEsc");

    HMENU help = CreatePopupMenu();
    AppendMenuW(help, MF_STRING, IDM_ABOUT, L"Про програму");

    HMENU bar = CreateMenu();
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)file, L"Файл");
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)edit, L"Правка");
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)help, L"Довідка");
    return bar;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
        g_font = MakeFont(10, FW_NORMAL);
        g_smallFont = MakeFont(9, FW_NORMAL);
        UpdateMenu(hWnd);
        return 0;

    case WM_RBUTTONDOWN:
    {
        POINT p{ (short)LOWORD(lParam), (short)HIWORD(lParam) };
        OnRightButton(hWnd, p);
        return 0;
    }

    case WM_MOUSEMOVE:
    {
        POINT p{ (short)LOWORD(lParam), (short)HIWORD(lParam) };
        g_cursor = p;
        g_cursorInside = InArea(hWnd, p);
        if (!g_tracking)
        {
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hWnd, 0 };
            g_tracking = TrackMouseEvent(&tme) != FALSE;
        }
        InvalidateRect(hWnd, nullptr, FALSE);
        return 0;
    }

    case WM_MOUSELEAVE:
        g_tracking = false;
        g_cursorInside = false;
        InvalidateRect(hWnd, nullptr, FALSE);
        return 0;

    case WM_KEYDOWN:
        switch (wParam)
        {
        case VK_ESCAPE:
            CancelPending(hWnd);
            break;
        case VK_DELETE:
            ClearAll(hWnd);
            break;
        case VK_BACK:
            Undo(hWnd);
            break;
        case 'Z':
            if (GetKeyState(VK_CONTROL) & 0x8000) Undo(hWnd);
            break;
        }
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDM_UNDO:   Undo(hWnd); break;
        case IDM_CANCEL: CancelPending(hWnd); break;
        case IDM_CLEAR:  ClearAll(hWnd); break;
        case IDM_EXIT:   DestroyWindow(hWnd); break;
        case IDM_ABOUT:
            MessageBoxW(hWnd,
                        L"Лабораторна робота №8 «Засоби керування вводом інформації», варіант 4.\n\n"
                        L"Малювання прямокутників мишею: перше натискання правої кнопки фіксує верхній лівий кут, "
                        L"друге — нижній правий. Координати зберігаються і використовуються для відновлення "
                        L"малюнка при перерисуванні вікна.\n\nВиконала: Гарбєр М.О., група ІА-з41",
                        L"Про програму", MB_OK | MB_ICONINFORMATION);
            break;
        }
        return 0;

    case WM_SIZE:
        InvalidateRect(hWnd, nullptr, FALSE);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        OnPaint(hWnd);
        return 0;

    case WM_DESTROY:
        DeleteObject(g_font);
        DeleteObject(g_smallFont);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow)
{
    SetProcessDPIAware();
    g_inst = hInstance;
    HDC screen = GetDC(nullptr);
    g_dpi = GetDeviceCaps(screen, LOGPIXELSX);
    ReleaseDC(nullptr, screen);

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.hIcon         = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hIconSm       = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hCursor       = LoadCursor(nullptr, IDC_CROSS);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc)) return 1;

    int w = S(900), h = S(600);
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    HWND hWnd = CreateWindowExW(0, kClassName, kTitle, WS_OVERLAPPEDWINDOW, x, y, w, h, nullptr, BuildMenu(),
                                hInstance, nullptr);
    if (!hWnd) return 1;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
