#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include "engine/Math/MathTypes.h"

namespace myEngine {

class DirectXCommon;

/// <summary>
/// オフスクリーンのレンダーテクスチャを管理し、ポストエフェクト用の描画先切り替えを行うクラス。
/// </summary>
class PostProcess {
public:
    /// <summary>
    /// 指定サイズのレンダーテクスチャと RTV / SRV を生成します。
    /// </summary>
    void Initialize(DirectXCommon* dxCommon, uint32_t width, uint32_t height);

    /// <summary>
    /// 描画先をレンダーテクスチャへ切り替え／元に戻します（必ずペアで呼び出す）。
    /// </summary>
    void PreDraw();
    void PostDraw();

    /// <summary>
    /// レンダーテクスチャの SRV インデックスおよびリソースを取得します。
    /// </summary>
    uint32_t GetSrvIndex() const { return srvIndex_; }
    ID3D12Resource* GetResource() const { return resource_.Get(); }

private:
    DirectXCommon* dxCommon_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> resource_ = nullptr;
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle_{};
    uint32_t srvIndex_ = 0;
};

} // namespace myEngine
