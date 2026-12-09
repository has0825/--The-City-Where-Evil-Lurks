#pragma once
#include <wrl.h>
#define DIRECTINPUT_VERSION 0x0800 // DirectInputのバージョン指定
#include <dinput.h>
#include <Xinput.h>
#include <cstdint>
#include <memory>
#include "MathTypes.h"

namespace myEngine {

// 前方宣言
class WinApp;

/// <summary>
/// キーボード・マウス・コントローラー(XInput)の入力を管理するシングルトンクラス。
/// DirectInputおよびXInputを使用して入力状態を取得します。
/// </summary>
class Input {
public:
    /// <summary>make_uniqueからコンストラクタを安全に呼び出すためのパスキー。</summary>
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class Input;
    };

    /// <summary>Passkey Idiom 用の公開コンストラクタ（クラス内部からのみ生成可能）。</summary>
    explicit Input(ConstructorKey) {}

    /// <summary>シングルトンインスタンスを取得する。</summary>
    static Input* GetInstance();

    /// <summary>DirectInputおよび入力デバイスを初期化する。</summary>
    void Initialize(WinApp* winApp);

    /// <summary>入力システムの終了処理を行う。</summary>
    void Finalize();

    /// <summary>毎フレームの入力状態をポーリングし、内部バッファを更新する。</summary>
    void Update();

    // --- 条件判定のための bool 型関数 ---

    /// <summary>指定キーが押されているか（プレス）を判定する。</summary>
    bool IsKeyPressed(uint8_t keyCode);

    /// <summary>指定キーが今フレームで押された瞬間か（トリガー）を判定する。</summary>
    bool IsKeyTriggered(uint8_t keyCode);

    /// <summary>指定キーが今フレームで離された瞬間か（リリース）を判定する。</summary>
    bool IsKeyReleased(uint8_t keyCode);

    /// <summary>マウスボタン（0:左, 1:右, 2:中）のプレス・トリガー・リリースを判定する。</summary>
    bool IsMousePressed(int buttonNumber);
    bool IsMouseTriggered(int buttonNumber);
    bool IsMouseReleased(int buttonNumber);

    /// <summary>マウスのウィンドウ内クライアント座標を取得する。</summary>
    Vector2 GetMousePosition() const { return mousePos_; }

    /// <summary>今フレームのマウスホイール回転量を取得する。</summary>
    int32_t GetWheelDelta() const { return wheelDelta_; }

    /// <summary>XInputコントローラーが接続されているかを判定する。</summary>
    bool IsControllerConnected() const { return isPadConnected_; }

    /// <summary>コントローラーボタンのプレス・トリガー・リリースを判定する。</summary>
    bool IsPadButtonPressed(uint16_t button) const;
    bool IsPadButtonTriggered(uint16_t button) const;
    bool IsPadButtonReleased(uint16_t button) const;

    /// <summary>左右トリガーのアナログ入力値（0.0f〜1.0f）を取得する。</summary>
    float GetLeftTrigger() const { return leftTrigger_; }
    float GetRightTrigger() const { return rightTrigger_; }

    /// <summary>左トリガーのデジタルプレス・トリガー・リリースを判定する。</summary>
    bool IsLeftTriggerPressed() const { return leftTriggerPressed_; }
    bool IsLeftTriggerTriggered() const { return leftTriggerPressed_ && !prevLeftTriggerPressed_; }
    bool IsLeftTriggerReleased() const { return !leftTriggerPressed_ && prevLeftTriggerPressed_; }

    /// <summary>右トリガーのデジタルプレス・トリガー・リリースを判定する。</summary>
    bool IsRightTriggerPressed() const { return rightTriggerPressed_; }
    bool IsRightTriggerTriggered() const { return rightTriggerPressed_ && !prevRightTriggerPressed_; }
    bool IsRightTriggerReleased() const { return !rightTriggerPressed_ && prevRightTriggerPressed_; }

    /// <summary>左右スティック入力（-1.0f〜+1.0f、X:右+、Y:上+、デッドゾーン適用済み）を取得する。</summary>
    Vector2 GetLeftStick() const { return leftStick_; }
    Vector2 GetRightStick() const { return rightStick_; }

    /// <summary>左スティックの各方向（左・右・上・下）への倒し込みトリガーを判定する。</summary>
    bool IsLeftStickLeftTriggered() const;
    bool IsLeftStickRightTriggered() const;
    bool IsLeftStickUpTriggered() const;
    bool IsLeftStickDownTriggered() const;

private:
    friend struct std::default_delete<Input>;
    /// <summary>シングルトン用のデストラクタおよびコピー禁止定義。</summary>
    ~Input() = default;
    Input(const Input&) = delete;
    const Input& operator=(const Input&) = delete;

    static std::unique_ptr<Input> sInstance_;

private:
    // --- クラスに関連したデータ (メンバ変数) ---

    // DirectInputのコアインターフェース
    Microsoft::WRL::ComPtr<IDirectInput8> directInput_ = nullptr;
    // キーボードデバイス
    Microsoft::WRL::ComPtr<IDirectInputDevice8> keyboard_ = nullptr;

    // 現在のフレームのキー入力状態 (256キー分)
    BYTE keys_[256] = {};
    // 前のフレームのキー入力状態 (トリガー判定用)
    BYTE prevKeys_[256] = {};
    // マウスボタンの入力状態 (0:左, 1:右, 2:中)
    bool mouseButtons_[3] = {};
    bool prevMouseButtons_[3] = {};
    // マウスのウィンドウ内クライアント座標
    Vector2 mousePos_ = { 0.0f, 0.0f };
    // マウスホイールのデルタ値
    int32_t wheelDelta_ = 0;
    // 前回デバイス入力を正常取得できたかどうかのフラグ
    bool wasAcquired_ = false;

    // コントローラー (XInput) の状態
    bool isPadConnected_ = false;
    XINPUT_STATE padState_{};
    XINPUT_STATE prevPadState_{};
    float leftTrigger_ = 0.0f;
    float rightTrigger_ = 0.0f;
    bool leftTriggerPressed_ = false;
    bool prevLeftTriggerPressed_ = false;
    bool rightTriggerPressed_ = false;
    bool prevRightTriggerPressed_ = false;
    Vector2 leftStick_ = { 0.0f, 0.0f };
    Vector2 prevLeftStick_ = { 0.0f, 0.0f };
    Vector2 rightStick_ = { 0.0f, 0.0f };
};

} // namespace myEngine
