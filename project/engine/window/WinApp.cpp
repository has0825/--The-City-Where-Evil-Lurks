#include "WinApp.h"
#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_win32.h"

// ImGuiのウィンドウプロシージャハンドラの前方宣言
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
#endif

// ★追加: timeBeginPeriodを使用するために必要
#pragma comment(lib, "winmm.lib")

namespace myEngine {

std::unique_ptr<WinApp> WinApp::sInstance_ = nullptr;

WinApp* WinApp::GetInstance() {
    if (!sInstance_) {
        sInstance_ = std::make_unique<WinApp>(ConstructorKey());
    }
    return sInstance_.get();
}

void WinApp::Initialize(const wchar_t* title) {
    // ★追加: システムタイマーの分解能を上げる（FPS安定化のため）
    timeBeginPeriod(1);

    title_ = title;

    // ウィンドウクラスの設定
    wc_.lpfnWndProc = WindowProc;
    wc_.lpszClassName = L"CG2WindowClass";
    wc_.hInstance = GetModuleHandle(nullptr);
    wc_.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc_.hbrBackground = CreateSolidBrush(RGB(4, 10, 26)); // 起動直後の白画面ちらつき防止

    // ウィンドウクラスの登録
    RegisterClassW(&wc_);

    // exe直接起動時（デバッガ未接続時）はボーダーレスフルスクリーン、VSデバッグ実行時は1280x720ウィンドウで起動
    bool isFullscreenExe = !IsDebuggerPresent();
    if (isFullscreenExe) {
        int screenW = GetSystemMetrics(SM_CXSCREEN);
        int screenH = GetSystemMetrics(SM_CYSCREEN);
        hwnd_ = CreateWindowW(
            wc_.lpszClassName,
            title_.c_str(),
            WS_POPUP,
            0,
            0,
            screenW,
            screenH,
            nullptr,
            nullptr,
            wc_.hInstance,
            nullptr
        );
    } else {
        // ウィンドウサイズの矩形を定義
        RECT wrc = { 0, 0, kClientWidth, kClientHeight };

        // クライアント領域を元に実際のウィンドウサイズへ調整
        AdjustWindowRect(&wrc, WS_OVERLAPPEDWINDOW, false);

        // ウィンドウの生成
        hwnd_ = CreateWindowW(
            wc_.lpszClassName,
            title_.c_str(),
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            wrc.right - wrc.left,
            wrc.bottom - wrc.top,
            nullptr,
            nullptr,
            wc_.hInstance,
            nullptr
        );
    }

    // ウィンドウを表示して初回メッセージを処理
    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
    ProcessMessage();
}

void WinApp::Finalize() {
    // ウィンドウを閉じる
    if (hwnd_) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }

    // ウィンドウクラスの登録解除
    UnregisterClassW(wc_.lpszClassName, wc_.hInstance);

    if (wc_.hbrBackground) {
        DeleteObject(wc_.hbrBackground);
        wc_.hbrBackground = nullptr;
    }

    // ★追加: システムタイマーの分解能を戻す
    timeEndPeriod(1);
}

bool WinApp::ProcessMessage() {
    MSG msg{};
    // メッセージキューに溜まっているメッセージをすべて処理し、「応答なし」を防ぐ
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            endRequest_ = true;
            break;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return endRequest_;
}

void WinApp::SetCursorVisible(bool visible) {
    if (cursorVisible_ == visible) {
        return;
    }
    cursorVisible_ = visible;
    SetCursor(cursorVisible_ ? LoadCursor(nullptr, IDC_ARROW) : nullptr);
}

LRESULT CALLBACK WinApp::WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    // ESCキーでいつでも安全にゲームを終了できるようにする
    if (msg == WM_KEYDOWN && wparam == VK_ESCAPE) {
        PostQuitMessage(0);
        return 0;
    }

#ifdef USE_IMGUI
    // ImGuiにメッセージを渡す（コンテキスト初期化済みの場合のみ）
    if (ImGui::GetCurrentContext() != nullptr && ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
        return true;
    }
#endif

    // 通常のメッセージ処理
    switch (msg) {
    case WM_SETCURSOR:
        if (!GetInstance()->cursorVisible_ && LOWORD(lparam) == HTCLIENT) {
            SetCursor(nullptr);
            return TRUE;
        }
        break;
    case WM_MOUSEWHEEL:
        GetInstance()->wheelDelta_ += GET_WHEEL_DELTA_WPARAM(wparam);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

} // namespace myEngine
