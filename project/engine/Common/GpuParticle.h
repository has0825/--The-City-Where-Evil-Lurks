#pragma once
#include "engine/Math/MathTypes.h"
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>

namespace myEngine {

/// <summary>
/// ComputeShader で更新する GPU パーティクル1粒分のデータ構造体。
/// </summary>
struct ParticleCS {
    Vector3 translate;
    Vector3 scale;
    float lifeTime;
    Vector3 velocity;
    float currentTime;
    Vector4 color;
};

/// <summary>
/// パーティクル描画用のビュー射影・ビルボード行列の定数バッファ構造体。
/// </summary>
struct PerView {
    Matrix4x4 viewProjection;
    Matrix4x4 billboardMatrix;
};

/// <summary>
/// 球状エミッターの位置・半径・射出数・射出間隔の定数バッファ構造体。
/// </summary>
struct EmitterSphere {
    Vector3 translate; // 位置
    float radius;      // 射出半径
    uint32_t count;    // 射出数
    float frequency;   // 射出間隔
    float frequencyTime; // 射出間隔調整用時間
    uint32_t emit;     // 射出許可
};

/// <summary>
/// フレーム単位の経過時間情報の定数バッファ構造体。
/// </summary>
struct PerFrame {
    float time;
    float deltaTime;
};

/// <summary>
/// ComputeShader によるGPUパーティクルの射出・更新・描画を管理するクラス。
/// </summary>
class GpuParticleManager {
public:
    static const uint32_t kMaxParticles = 131072;

    /// <summary>
    /// パーティクル用リソースと SRV / UAV を生成します。
    /// </summary>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// ビュー行列・経過時間を更新します。
    /// </summary>
    void Update(const Matrix4x4& viewProjection, const Matrix4x4& billboardMatrix, float deltaTime);

    /// <summary>
    /// エミッター設定に従ってパーティクルを射出します（指定位置・個数での即時射出も可能）。
    /// </summary>
    void Emit();
    void TriggerEmit(const Vector3& position, uint32_t count);

    /// <summary>
    /// ComputeShader でパーティクルの位置・寿命を更新します。
    /// </summary>
    void UpdateCS();

    /// <summary>
    /// パーティクルをインスタンシング描画します。
    /// </summary>
    void Draw(ID3D12GraphicsCommandList* commandList, D3D12_GPU_DESCRIPTOR_HANDLE textureHandle, D3D12_VERTEX_BUFFER_VIEW* vbView, D3D12_INDEX_BUFFER_VIEW* ibView);

    /// <summary>
    /// エミッターの位置を設定します。
    /// </summary>
    void SetTranslate(const Vector3& translate) {
        if (emitterData_) {
            emitterData_->translate = translate;
        }
    }

private:
    /// <summary>
    /// GPU バッファリソースおよび SRV / UAV を生成します。
    /// </summary>
    void CreateResource();
    void CreateSrvUav();

private:
    ID3D12Device* device_ = nullptr;
    
    // パーティクルリソース (DEFAULT heap)
    Microsoft::WRL::ComPtr<ID3D12Resource> particleResource_;
    
    // FreeListリソース (DEFAULT heap)
    Microsoft::WRL::ComPtr<ID3D12Resource> freeListIndexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> freeListResource_;
    
    // Emitterリソース (UPLOAD heap)
    Microsoft::WRL::ComPtr<ID3D12Resource> emitterResource_;
    EmitterSphere* emitterData_ = nullptr;

    // PerFrameリソース (UPLOAD heap)
    Microsoft::WRL::ComPtr<ID3D12Resource> perFrameResource_;
    PerFrame* perFrameData_ = nullptr;

    // PerViewリソース (UPLOAD heap)
    Microsoft::WRL::ComPtr<ID3D12Resource> perViewResource_;
    PerView* perViewData_ = nullptr;

    // デスクリプタ
    uint32_t srvIndex_ = 0;
    uint32_t uavIndex_ = 0;
    uint32_t freeListIndexUavIndex_ = 0;
    uint32_t freeListUavIndex_ = 0;
    
    D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU_ = {};
    D3D12_GPU_DESCRIPTOR_HANDLE uavHandleGPU_ = {};
    D3D12_GPU_DESCRIPTOR_HANDLE freeListIndexUavHandleGPU_ = {};
    D3D12_GPU_DESCRIPTOR_HANDLE freeListUavHandleGPU_ = {};

    float time_ = 0.0f;
};

} // namespace myEngine
