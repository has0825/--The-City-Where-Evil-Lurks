#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include "externals/DirectXTex/DirectXTex.h"
#include "externals/DirectXTex/d3dx12.h"
#include "../Math/MathTypes.h"

namespace myEngine {

/// <summary>
/// 指定サイズのアップロードヒープ上バッファリソースを生成します。
/// </summary>
Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(ID3D12Device* device, size_t sizeInBytes);

/// <summary>
/// UAV として使用可能なデフォルトヒープ上バッファリソースを生成します。
/// </summary>
Microsoft::WRL::ComPtr<ID3D12Resource> CreateUAVBufferResource(ID3D12Device* device, size_t sizeInBytes);

/// <summary>
/// 指定タイプ・数のディスクリプタヒープを生成します。
/// </summary>
Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(ID3D12Device* device, D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);

/// <summary>
/// テクスチャのメタデータに基づいてテクスチャリソースを生成します。
/// </summary>
Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource(ID3D12Device* device, const DirectX::TexMetadata& metadata);

/// <summary>
/// 深度ステンシル用テクスチャリソースを生成します。
/// </summary>
Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(ID3D12Device* device, int32_t width, int32_t height);

/// <summary>
/// クリアカラー付きのレンダーテクスチャリソースを生成します。
/// </summary>
Microsoft::WRL::ComPtr<ID3D12Resource> CreateRenderTextureResource(ID3D12Device* device, uint32_t width, uint32_t height, DXGI_FORMAT format, const Vector4& clearColor);

/// <summary>
/// ミップマップ付きテクスチャデータを GPU へアップロードします。
/// </summary>
/// <returns>アップロードに使用した中間リソース（転送完了まで保持が必要）</returns>
[[nodiscard]]
Microsoft::WRL::ComPtr<ID3D12Resource> UploadTextureData(ID3D12Resource* texture, const DirectX::ScratchImage& mipImages, ID3D12Device* device, ID3D12GraphicsCommandList* commandList = nullptr);

/// <summary>
/// 画像ファイルを読み込み、ミップマップを生成して返します。
/// </summary>
DirectX::ScratchImage LoadTexture(const std::string& filePath);

/// <summary>
/// ディスクリプタヒープ内の指定インデックスの CPU / GPU ハンドルを取得します。
/// </summary>
D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(ID3D12DescriptorHeap* descriptorHeap, uint32_t descriptorSize, uint32_t index);
D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(ID3D12DescriptorHeap* descriptorHeap, uint32_t descriptorSize, uint32_t index);

} // namespace myEngine
