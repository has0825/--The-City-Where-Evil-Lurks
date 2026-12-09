#pragma once
#include <Windows.h>
#include <cstdint>
#include <memory>
#include <string>

namespace myEngine {

/// <summary>
/// Win32 ウィンドウの生成・メッセージ処理・マウス入力補助を行うシングルトンクラス。
/// </summary>
class WinApp {
public:
    // ウィンドウサイズ
    static const int32_t kClientWidth = 1280;
    static const int32_t kClientHeight = 720;

public:
    /// <summary>make_uniqueからコンストラクタを安全に呼び出すためのパスキー。</summary>
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class WinApp;
    };

    /// <summary>Passkey Idiom 用の公開コンストラクタ（クラス内部からのみ生成可能）。</summary>
    explicit WinApp(ConstructorKey) {}

    /// <summary>
    /// シングルトンインスタンスを取得します。
    /// </summary>
    static WinApp* GetInstance();

    /// <summary>
    /// ウィンドウクラスを登録しウィンドウを生成します。
    /// </summary>
    /// <param name="title">ウィンドウタイトル</param>
    void Initialize(const wchar_t* title = L"CG2");

    /// <summary>
    /// ウィンドウを破棄しシステムタイマー設定を元に戻します。
    /// </summary>
    void Finalize();

    /// <summary>
    /// 溜まっているウィンドウメッセージを処理します。
    /// </summary>
    /// <returns>終了メッセージを受け取った場合は true</returns>
    bool ProcessMessage();

    /// <summary>
    /// ウィンドウハンドルおよびインスタンスハンドルを取得します。
    /// </summary>
    HWND GetHwnd() const { return hwnd_; }
    HINSTANCE GetHInstance() const { return wc_.hInstance; }

    /// <summary>
    /// 終了がリクエストされたかを取得します。
    /// </summary>
    bool IsEndRequested() const { return endRequest_; }

    /// <summary>
    /// マウスホイールの回転量を取得・リセットします。
    /// </summary>
    int32_t GetWheelDelta() const { return wheelDelta_; }
    void ResetWheelDelta() { wheelDelta_ = 0; }

    /// <summary>
    /// マウスカーソルの表示状態を設定・取得します。
    /// </summary>
    void SetCursorVisible(bool visible);
    bool IsCursorVisible() const { return cursorVisible_; }

private:
    friend struct std::default_delete<WinApp>;
    ~WinApp() = default;
    WinApp(const WinApp&) = delete;
    const WinApp& operator=(const WinApp&) = delete;

    static std::unique_ptr<WinApp> sInstance_;

    /// <summary>
    /// ウィンドウプロシージャ。各種ウィンドウメッセージを処理します。
    /// </summary>
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

private:
    HWND hwnd_ = nullptr;
    WNDCLASSW wc_{};
    std::wstring title_;
    bool endRequest_ = false;
    int32_t wheelDelta_ = 0;
    bool cursorVisible_ = true;
};

} // namespace myEngine
