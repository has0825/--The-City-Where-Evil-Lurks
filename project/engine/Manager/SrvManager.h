#pragma once
#include "DirectXCommon.h" // DirectXBaseがDirectXCommonを指していると想定
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <memory>
#include <assert.h>

namespace myEngine {

/// <summary>SRV/UAV用デスクリプタヒープの割り当てとビュー生成を管理するシングルトンクラス。</summary>
class SrvManager {
public:
    template <class T> using ComPtr = Microsoft::WRL::ComPtr<T>;

    /// <summary>make_uniqueからコンストラクタを安全に呼び出すためのパスキー。</summary>
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class SrvManager;
    };

    /// <summary>Passkey Idiom 用の公開コンストラクタ（クラス内部からのみ生成可能）。</summary>
    explicit SrvManager(ConstructorKey) {}

    /// <summary>シングルトンインスタンスを取得する。</summary>
    static SrvManager* GetInstance();

    /// <summary>終了処理を行う。</summary>
    void Finalize();

    /// <summary>SRV用デスクリプタヒープを初期化する。</summary>
    void Initialize(DirectXCommon* dxCommon);

    /// <summary>描画前にコマンドリストへデスクリプタヒープを設定する。</summary>
    void PreDraw();

    /// <summary>次に使用可能なSRVインデックスを確保して返す。</summary>
    uint32_t Allocate();

    /// <summary>2Dテクスチャおよびキューブマップ用のSRVを生成する。</summary>
    void CreateSRVforTexture2D(uint32_t srvIndex, ID3D12Resource* pResource, DXGI_FORMAT Format, UINT MipLevels);
    void CreateSRVforTextureCube(uint32_t srvIndex, ID3D12Resource* pResource, DXGI_FORMAT Format, UINT MipLevels);

    /// <summary>StructuredBuffer用のSRVを生成する。</summary>
    void CreateSRVforStructuredBuffer(uint32_t srvIndex, ID3D12Resource* pResource, UINT numElements, UINT structureByteStride);

    /// <summary>StructuredBuffer用のUAVを生成する。</summary>
    void CreateUAVforStructuredBuffer(uint32_t srvIndex, ID3D12Resource* pResource, UINT numElements, UINT structureByteStride);

    /// <summary>指定インデックスのCPU/GPUデスクリプタハンドルを取得する。</summary>
    D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(uint32_t index);
    D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(uint32_t index);

    /// <summary>グラフィックスおよびコンピュートのルートデスクリプタテーブルにSRVを設定する。</summary>
    void SetGraphicsRootDescriptorTable(UINT RootParameterIndex, uint32_t srvIndex);
    void SetComputeRootDescriptorTable(UINT RootParameterIndex, uint32_t srvIndex);

    /// <summary>管理しているデスクリプタヒープを取得する。</summary>
    ID3D12DescriptorHeap* GetDescriptorHeap() { return descriptorHeap_.Get(); }

    /// <summary>デスクリプタ1つ分のサイズを取得する。</summary>
    uint32_t GetDescriptorSize() const { return descriptorSize_; }

    static const uint32_t kMaxSRVCount;

private:
    friend struct std::default_delete<SrvManager>;
    /// <summary>シングルトン用のデストラクタおよびコピー禁止定義。</summary>
    ~SrvManager() = default;
    SrvManager(const SrvManager&) = delete;
    SrvManager& operator=(const SrvManager&) = delete;

    static std::unique_ptr<SrvManager> sInstance_;

    DirectXCommon* dxCommon_ = nullptr;
    ComPtr<ID3D12DescriptorHeap> descriptorHeap_ = nullptr;
    uint32_t descriptorSize_ = 0;
    uint32_t useIndex_ = 0;
};

} // namespace myEngine
