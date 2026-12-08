#pragma once
#include <d3d12.h>
#include <wrl.h>
#include "DataTypes.h"

namespace myEngine {

/// <summary>
/// キューブマップテクスチャを用いた天球（スカイボックス）の生成と描画を行うクラス。
/// </summary>
class Skybox {
public:
    /// <summary>
    /// 立方体の頂点バッファと定数バッファを生成します。
    /// </summary>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// 指定したWVP行列とキューブマップでスカイボックスを描画します。
    /// </summary>
    void Draw(ID3D12GraphicsCommandList* commandList, const Matrix4x4& wvp, D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle);

private:
    /// <summary>
    /// スカイボックス用の位置のみの頂点構造体。
    /// </summary>
    struct VertexPos {
        Vector4 position;
    };

    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

    Microsoft::WRL::ComPtr<ID3D12Resource> constBuffer_;
    Matrix4x4* constData_ = nullptr;
};

} // namespace myEngine
