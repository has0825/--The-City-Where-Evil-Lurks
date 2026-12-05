#include "Input.h"
#include "WinApp.h" // 初期化にWinAppが必要
#include <cassert>  // assert()用
#include <cstring>  // memcpy用
#include <windows.h> // ★GetAsyncKeyState用に追加

// DirectInputのライブラリをリンク
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

Input* Input::GetInstance() {
    static Input instance;
    return &instance;
}

// 1. 初期化処理
void Input::Initialize(WinApp* winApp) {
    HRESULT hr;

    // DirectInputオブジェクトの作成
    hr = DirectInput8Create(
        winApp->GetHInstance(), // WinAppからインスタンスハンドルを取得
        DIRECTINPUT_VERSION,
        IID_IDirectInput8,
        (void**)&directInput_,
        nullptr);
    assert(SUCCEEDED(hr));

    // キーボードデバイスの作成
    hr = directInput_->CreateDevice(GUID_SysKeyboard, &keyboard_, nullptr);
    assert(SUCCEEDED(hr));

    // 入力データ形式の設定 (DirectInputに「キーボード」として認識させる)
    hr = keyboard_->SetDataFormat(&c_dfDIKeyboard);
    assert(SUCCEEDED(hr));

    // 協力レベルの設定 (フォアグラウンド・非占有モード)
    // DISCL_FOREGROUND: ウィンドウがアクティブな時だけ入力を受け取る
    // DISCL_NONEXCLUSIVE: 他のアプリも入力を受け取れる
    hr = keyboard_->SetCooperativeLevel(
        winApp->GetHwnd(), // WinAppからウィンドウハンドルを取得
        DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
    assert(SUCCEEDED(hr));
}

// 終了処理
void Input::Finalize() {
    if (keyboard_) {
        keyboard_->Unacquire(); // デバイスの制御権を解放
    }
    keyboard_.Reset();
    directInput_.Reset();
}

// 2. 毎フレーム処理
void Input::Update() {
    // --- マウス状態の更新 (ウィンドウがフォアグラウンドの時のみボタン入力を受け付ける) ---
    HWND hwnd = WinApp::GetInstance()->GetHwnd();
    bool isActiveWindow = (hwnd != nullptr && GetForegroundWindow() == hwnd);

    constexpr int kMouseVKeys[3] = { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON };
    for (int i = 0; i < 3; ++i) {
        prevMouseButtons_[i] = mouseButtons_[i];
        mouseButtons_[i] = isActiveWindow && ((GetAsyncKeyState(kMouseVKeys[i]) & 0x8000) != 0);
    }

    POINT cursorPos{};
    if (GetCursorPos(&cursorPos) && hwnd != nullptr) {
        ScreenToClient(hwnd, &cursorPos);
        mousePos_.x = static_cast<float>(cursorPos.x);
        mousePos_.y = static_cast<float>(cursorPos.y);
    }

    // マウスホイールの更新
    wheelDelta_ = WinApp::GetInstance()->GetWheelDelta();
    WinApp::GetInstance()->ResetWheelDelta();

    // --- キーボードの入力を取得開始 (制御権の取得) ---
    HRESULT hr = keyboard_->Acquire();

    // デバイスがロストしているか、他のアプリが制御している場合は再試行
    if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
        hr = keyboard_->Acquire();
        if (FAILED(hr)) {
            // それでも失敗したら、今フレームのキーボード更新は諦める
            wasAcquired_ = false;
            return;
        }
    }

    // キー状態の取得 (現在の状態を一時バッファに格納)
    BYTE currentKeys[256] = {};
    hr = keyboard_->GetDeviceState(sizeof(currentKeys), currentKeys);
    if (FAILED(hr)) {
        // 取得失敗
        wasAcquired_ = false;
        return;
    }

    if (!wasAcquired_) {
        // 前回取得に失敗していた、またはこれが最初の取得成功フレームなら、
        // 前フレームとの差分を作らないように両方のバッファを現在の状態で初期化する
        std::memcpy(keys_, currentKeys, sizeof(keys_));
        std::memcpy(prevKeys_, currentKeys, sizeof(prevKeys_));
        wasAcquired_ = true;
    } else {
        // 通常の更新 (前フレームの状態を保存し、新入力を反映)
        std::memcpy(prevKeys_, keys_, sizeof(keys_));
        std::memcpy(keys_, currentKeys, sizeof(keys_));
    }
}

// 3. 条件判定のための bool 型関数 (Press)
bool Input::IsKeyPressed(uint8_t keyCode) {
    // 指定されたキーの最上位ビット (0x80) が立っていれば「押されている」
    return (keys_[keyCode] & 0x80);
}

// 4. 条件判定のための bool 型関数 (Trigger)
bool Input::IsKeyTriggered(uint8_t keyCode) {
    // (今押されている) AND (前は押されていない)
    return (keys_[keyCode] & 0x80) && !(prevKeys_[keyCode] & 0x80);
}

// 5. 条件判定のための bool 型関数 (Release)
bool Input::IsKeyReleased(uint8_t keyCode) {
    // (今は押されていない) AND (前は押されていた)
    return !(keys_[keyCode] & 0x80) && (prevKeys_[keyCode] & 0x80);
}

// ===========================================
// ★追加: マウスボタンの判定 (Press / Trigger / Release)
// ===========================================
bool Input::IsMousePressed(int buttonNumber) {
    if (buttonNumber < 0 || buttonNumber >= 3) {
        return false;
    }
    return mouseButtons_[buttonNumber];
}

bool Input::IsMouseTriggered(int buttonNumber) {
    if (buttonNumber < 0 || buttonNumber >= 3) {
        return false;
    }
    return mouseButtons_[buttonNumber] && !prevMouseButtons_[buttonNumber];
}

bool Input::IsMouseReleased(int buttonNumber) {
    if (buttonNumber < 0 || buttonNumber >= 3) {
        return false;
    }
    return !mouseButtons_[buttonNumber] && prevMouseButtons_[buttonNumber];
}