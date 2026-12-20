// Native input box for Korean text. Geometry Dash's own text fields have no IME,
// so Hangul can only be typed into a real Windows edit control.
#include "platform.hpp"

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

namespace aimd::platform {

namespace {

constexpr wchar_t kClassName[] = L"AIMapDesignerInputWnd";
constexpr int kEditId = 1001;
constexpr int kClientWidth = 460;
constexpr int kClientHeight = 170;

struct DialogState {
    HWND edit = nullptr;
    bool done = false;
    bool accepted = false;
    std::wstring text;
};

std::wstring widen(std::string const& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), n);
    return out;
}

std::string narrow(std::wstring const& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), n, nullptr, nullptr);
    return out;
}

LRESULT CALLBACK inputWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto state = reinterpret_cast<DialogState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_NCCREATE: {
            auto create = reinterpret_cast<CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (state && (id == IDOK || id == IDCANCEL)) {
                if (id == IDOK && state->edit) {
                    int len = GetWindowTextLengthW(state->edit);
                    std::wstring buffer(static_cast<size_t>(len) + 1, L'\0');
                    GetWindowTextW(state->edit, buffer.data(), len + 1);
                    buffer.resize(static_cast<size_t>(len));
                    state->text = buffer;
                }
                state->accepted = id == IDOK;
                state->done = true;
                return 0;
            }
            break;
        }
        case DM_GETDEFID:
            return MAKELRESULT(IDOK, DC_HASDEFID);
        case WM_CLOSE:
            if (state) {
                state->accepted = false;
                state->done = true;
            }
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

HINSTANCE moduleInstance() {
    HMODULE module = nullptr;
    if (GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&inputWndProc), &module
        ) && module) {
        return module;
    }
    return GetModuleHandleW(nullptr);
}

bool ensureClass(HINSTANCE instance) {
    WNDCLASSEXW existing{};
    existing.cbSize = sizeof(existing);
    if (GetClassInfoExW(instance, kClassName, &existing)) return true;
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = inputWndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));  // IDC_ARROW
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wc.lpszClassName = kClassName;
    return RegisterClassExW(&wc) != 0;
}

HWND makeChild(
    DWORD exStyle, wchar_t const* cls, wchar_t const* text, DWORD style,
    int x, int y, int w, int h, HWND parent, int id, HINSTANCE instance
) {
    return CreateWindowExW(
        exStyle, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr
    );
}

} // namespace

bool hasNativeTextInput() {
    return true;
}

bool promptText(std::string const& titleUtf8, std::string const& promptUtf8, std::string& outUtf8) {
    HINSTANCE instance = moduleInstance();
    if (!ensureClass(instance)) return false;

    HWND owner = GetActiveWindow();
    if (!owner) owner = GetForegroundWindow();

    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    DWORD exStyle = WS_EX_DLGMODALFRAME | WS_EX_TOPMOST;
    RECT rect{0, 0, kClientWidth, kClientHeight};
    AdjustWindowRectEx(&rect, style, FALSE, exStyle);
    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;
    RECT ownerRect{};
    if (owner && GetWindowRect(owner, &ownerRect)) {
        x = ownerRect.left + ((ownerRect.right - ownerRect.left) - width) / 2;
        y = ownerRect.top + ((ownerRect.bottom - ownerRect.top) - height) / 2;
    }

    DialogState state;
    std::wstring title = widen(titleUtf8);
    HWND hwnd = CreateWindowExW(
        exStyle, kClassName, title.c_str(), style, x, y, width, height, owner, nullptr, instance, &state
    );
    if (!hwnd) return false;

    HFONT font = CreateFontW(
        -15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Malgun Gothic"
    );

    std::wstring prompt = widen(promptUtf8);
    HWND label = makeChild(0, L"STATIC", prompt.c_str(), 0, 14, 10, kClientWidth - 28, 62, hwnd, 0, instance);
    HWND edit = makeChild(
        WS_EX_CLIENTEDGE, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
        14, 78, kClientWidth - 28, 28, hwnd, kEditId, instance
    );
    HWND ok = makeChild(
        0, L"BUTTON", L"보내기", WS_TABSTOP | BS_DEFPUSHBUTTON,
        kClientWidth - 220, 122, 100, 34, hwnd, IDOK, instance
    );
    HWND cancel = makeChild(
        0, L"BUTTON", L"취소", WS_TABSTOP | BS_PUSHBUTTON,
        kClientWidth - 114, 122, 100, 34, hwnd, IDCANCEL, instance
    );
    state.edit = edit;
    if (edit) SendMessageW(edit, EM_SETLIMITTEXT, 500, 0);
    if (font) {
        for (HWND child : {label, edit, ok, cancel}) {
            if (child) SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        }
    }

    if (owner) EnableWindow(owner, FALSE);
    ShowWindow(hwnd, SW_SHOW);
    SetForegroundWindow(hwnd);
    if (edit) SetFocus(edit);

    // Modal loop: keeps the game window painted while the box is open.
    MSG msg{};
    bool quit = false;
    while (!state.done) {
        BOOL result = GetMessageW(&msg, nullptr, 0, 0);
        if (result == 0) {
            quit = true;
            break;
        }
        if (result == -1) break;
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (owner) EnableWindow(owner, TRUE);
    DestroyWindow(hwnd);
    if (owner) SetForegroundWindow(owner);
    if (font) DeleteObject(font);
    if (quit) PostQuitMessage(static_cast<int>(msg.wParam));

    if (!state.accepted) return false;
    outUtf8 = narrow(state.text);
    return true;
}

} // namespace aimd::platform

#else

namespace aimd::platform {

bool hasNativeTextInput() {
    return false;
}

bool promptText(std::string const&, std::string const&, std::string&) {
    return false;
}

} // namespace aimd::platform

#endif
