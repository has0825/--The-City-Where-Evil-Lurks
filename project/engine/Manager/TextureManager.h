#pragma once
#include <string>
#include <unordered_map>
#include <memory>
#include <d3d12.h>
#include <wrl.h>
#include "externals/DirectXTex/DirectXTex.h"

namespace myEngine {

/// <summary>テクスチャの読み込み・キャッシュ・SRV管理を行うシングルトンクラス。</summary>
class TextureManager {
public:
    /// <summary>make_uniqueからコンストラクタを安全に呼び出すためのパスキー。</summary>
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class TextureManager;
    };

    /// <summary>Passkey Idiom 用の公開コンストラクタ（クラス内部からのみ生成可能）。</summary>
    explicit TextureManager(ConstructorKey) {}

    /// <summary>シングルトンインスタンスを取得する。</summary>
    static TextureManager* GetInstance();

    /// <summary>デバイスと基準ディレクトリを設定し、SRVヒープ等を初期化する。</summary>
    void Initialize(ID3D12Device* device, const std::string& directoryPath = "resources/");

    /// <summary>次に使用可能なSRVデスクリプタインデックスを確保して返す。</summary>
    uint32_t Allocate();

    /// <summary>指定ファイル名のテクスチャを読み込みキャッシュに登録する。</summary>
    void LoadTexture(const std::string& fileName);

    /// <summary>読み込み済みテクスチャのGPUデスクリプタハンドルを取得する。</summary>
    D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(const std::string& fileName);

    /// <summary>テクスチャ用SRVデスクリプタヒープを取得する。</summary>
    ID3D12DescriptorHeap* GetSrvHeap() { return srvHeap_.Get(); }

    /// <summary>読み込み済みテクスチャのメタデータを取得する。</summary>
    const DirectX::TexMetadata& GetMetaData(const std::string& fileName);

private:
    friend struct std::default_delete<TextureManager>;
    /// <summary>シングルトン用のデストラクタおよびコピー禁止定義。</summary>
    ~TextureManager() = default;
    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

    static std::unique_ptr<TextureManager> sInstance_;

private:
    /// <summary>テクスチャ1枚分のGPUリソース・SRVハンドル・メタデータを保持する構造体。</summary>
    struct TextureData {
        Microsoft::WRL::ComPtr<ID3D12Resource> resource;
        D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU;
        D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU;
        DirectX::TexMetadata metadata;
    };

    ID3D12Device* device_ = nullptr;
    std::string directoryPath_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> srvHeap_;
    uint32_t useDescriptorIndex_ = 0;
    uint32_t descriptorSizeSRV_ = 0;
    std::unordered_map<std::string, TextureData> textureDatas_;

    // テクスチャ読み込み用コマンドリスト
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator_;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;
};

} // namespace myEngine
