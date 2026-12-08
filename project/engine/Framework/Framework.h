#pragma once
#include <Windows.h>
#include <wrl/client.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <memory>
#include <string>

#include "WinApp.h"
#include "DirectXCommon.h"
#include "Audio.h"
#include "GraphicsPipeline.h"
#include "D3D12Util.h"

namespace myEngine {

/// <summary>
/// エンジン基盤（ウィンドウ・DirectX・オーディオ・パイプライン）の初期化とメインループを提供する基底フレームワーククラス。
/// ゲーム固有処理は派生クラスで実装する。
/// </summary>
class Framework {
public:
    /// <summary>
    /// 仮想デストラクタ。
    /// </summary>
    virtual ~Framework() = default;

    /// <summary>
    /// 初期化・メインループ・終了処理を一括で実行します。
    /// </summary>
    void Run();

    /// <summary>
    /// 初期化・終了・更新・描画処理を行います（派生クラスで拡張可能）。
    /// </summary>
    virtual void Initialize();
    virtual void Finalize();
    virtual void Update();
    virtual void Draw();

    /// <summary>
    /// アプリケーションの終了要求があるかを判定します。
    /// </summary>
    /// <returns>終了要求があれば true</returns>
    virtual bool IsEndRequest();

    /// <summary>
    /// 各シーンから共通リソース（オーディオ・パイプライン・SRVヒープ）を取得します。
    /// </summary>
    Audio* GetAudio() const { return audio_.get(); }
    GraphicsPipeline* GetGraphicsPipeline() const { return graphicsPipeline_; }
    ID3D12DescriptorHeap* GetSrvDescriptorHeap() const { return srvDescriptorHeap_.Get(); }
    UINT GetDescriptorSizeSRV() const { return descriptorSizeSRV_; }

protected:

    WinApp* winApp_ = nullptr;
    DirectXCommon* dxCommon_ = nullptr;
    std::unique_ptr<Audio> audio_;
    GraphicsPipeline* graphicsPipeline_ = nullptr;

    // SRVヒープ（汎用的に使うためここに保持）
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> srvDescriptorHeap_;
    UINT descriptorSizeSRV_ = 0;

#ifdef USE_IMGUI
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> imguiDescriptorHeap_;
#endif
};

} // namespace myEngine
