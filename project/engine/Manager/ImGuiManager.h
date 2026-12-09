#pragma once
#include <d3d12.h>
#include <cstdint> // uint32_t のために必須
#include <memory>

namespace myEngine {

// 前方宣言
class WinApp;
class DirectXCommon;

/// <summary>ImGuiの初期化・フレーム更新・描画を管理するシングルトンクラス。</summary>
class ImGuiManager {
public:
    /// <summary>make_uniqueからコンストラクタを安全に呼び出すためのパスキー。</summary>
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class ImGuiManager;
    };

    /// <summary>Passkey Idiom 用の公開コンストラクタ（クラス内部からのみ生成可能）。</summary>
    explicit ImGuiManager(ConstructorKey) {}

    /// <summary>シングルトンインスタンスを取得する。</summary>
    static ImGuiManager* GetInstance();

    /// <summary>ImGuiの初期化処理を行う。</summary>
    void Initialize(WinApp* winAPI, DirectXCommon* dxBase);

    /// <summary>ImGuiの終了処理を行う。</summary>
    void Finalize();

    /// <summary>ImGuiフレームの開始および終了処理を行う。</summary>
    void Begin();
    void End();

    /// <summary>ImGuiの描画コマンドを発行する。</summary>
    void Draw();

private:
    friend struct std::default_delete<ImGuiManager>;
    /// <summary>シングルトン用のデストラクタおよびコピー禁止定義。</summary>
    ~ImGuiManager() = default;
    ImGuiManager(const ImGuiManager&) = delete;
    ImGuiManager& operator=(const ImGuiManager&) = delete;

    static std::unique_ptr<ImGuiManager> sInstance_;

    // ご提示のスニペット通りのメンバ変数
    WinApp* winAPI_ = nullptr;
    DirectXCommon* dxBase_ = nullptr;
    ID3D12DescriptorHeap* srvHeap_ = nullptr;
    uint32_t srvIndex_ = 0;
    D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU_;
    D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU_;
};

} // namespace myEngine
