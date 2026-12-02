#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <vector>
#include <random>
#include "DataTypes.h" // Matrix4x4やVector3などの定義が含まれるヘッダー
#include "Model.h"

class ParticleManager {
public:
    // GPUへの転送用構造体（シェーダー側と一致させる）
    struct ParticleForGPU {
        Matrix4x4 WVP;
        Matrix4x4 World;
        Vector4 color;
        Matrix4x4 uvTransform;
    };

    // CPUでのパーティクル挙動計算用構造体
    struct Particle {
        Vector3 position;
        Vector3 velocity;
        Vector3 rotate;
        Vector3 scale;
        Vector4 color;
        float lifeTime;
        float currentTime;
        Matrix4x4 uvTransform;
        float gravity = 0.0f; // 重力加速度の倍率
        int effectType = 0;   // エフェクトの種類識別子

        // 花火用拡張パラメータ
        float drag = 0.0f;                  // 空気抵抗係数
        Vector3 startColor = { 1.0f, 1.0f, 1.0f }; // 初期色
        Vector3 endColor = { 1.0f, 1.0f, 1.0f };   // 終盤色
        float startScale = 1.0f;            // 初期スケール
        float endScale = 1.0f;              // 終了スケール
        float flickerFreq = 0.0f;           // 点滅周波数 (0で無効)
        float subEmitTimer = 0.0f;          // 残光火の粉の生成タイマー
        bool emitSubTrail = false;          // 飛行中に残光火の粉を生成するか
        bool useFireworkCurve = false;      // 花火専用の物理・色カーブを使うか
        bool isCloudSmoke = false;          // 雲スモーク専用の穏やかなアルファカーブを使うか
        
        enum class Type {
            kBillboard, // ビルボード板ポリゴン
            kRotation,  // 任意の回転板ポリゴン
        } type;
    };

    void Initialize(ID3D12Device* device);
    
    // カメラの各種行列、デルタタイムを受け取って更新（自動オブジェクトプールを含む）
    void Update(
        const Matrix4x4& viewProjectionMatrix, 
        const Matrix4x4& billboardMatrix, 
        float deltaTime,
        float cameraZ,
        const Vector3& fighterWorldPos,
        bool isBoosting,
        bool isFighterMode,
        int currentEffect,
        const Vector3& emitterPos,
        const Vector3& leftJetPos = { 0.0f, 0.0f, 0.0f },
        const Vector3& rightJetPos = { 0.0f, 0.0f, 0.0f },
        const Vector3& jetDirection = { 0.0f, 0.0f, 1.0f },
        float playerSpeed = 0.0f);
        
    // 描画処理（各種モデルと対応するテクスチャSRVハンドルを受け取って一括描画）
    void Draw(
        ID3D12GraphicsCommandList* commandList,
        Model* particleModel,
        Model* ringModel,
        Model* cylinderModel,
        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE gradationSrvHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE textSrvHandle);

    // 火事煙専用描画（通常アルファブレンド用）
    void DrawSmoke(
        ID3D12GraphicsCommandList* commandList,
        Model* particleModel,
        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle);

    // エフェクト発生用API
    void EmitHit(const Vector3& emitterPos);
    void EmitRing(const Vector3& emitterPos, const Vector3& color = { 1.0f, 0.5f, 0.1f });
    void EmitCylinder(const Vector3& emitterPos, const Vector3& color = { 1.0f, 0.5f, 0.1f });
    void EmitLaserThread(const Vector3& emitterPos, const Vector3& targetPos);
    
    // 新規追加の派手なエフェクト
    void EmitFlame(const Vector3& emitterPos, float speed, int count, const Vector3& color);
    void EmitLightning(const Vector3& emitterPos, float speed, int count, const Vector3& color);
    void EmitSlash(const Vector3& emitterPos, float speed, int count, const Vector3& color);
    void EmitGravityVortex(const Vector3& emitterPos, float speed, int count, const Vector3& color);
    void EmitGravityOut(const Vector3& emitterPos, int count, const Vector3& color);
    void EmitCustomSparks(const Vector3& emitterPos, float speed, int count, const Vector3& color, float gravity);
    void EmitGlacial(const Vector3& emitterPos, float speed, int count, const Vector3& color);
    void EmitDigitalGlitch(const Vector3& emitterPos, float speed, int count, const Vector3& color);
    void EmitAeroWind(const Vector3& emitterPos, float speed, int count, const Vector3& color);
    void EmitHolyLight(const Vector3& emitterPos, float speed, int count, const Vector3& color);
    void EmitChaosVoid(const Vector3& emitterPos, float speed, int count, const Vector3& color);
    void EmitWhiteCross(const Vector3& emitterPos, const Vector3& right = { 1.0f, 0.0f, 0.0f }, const Vector3& up = { 0.0f, 1.0f, 0.0f });
    void Clear();
    void EmitMegaRing(const Vector3& emitterPos, const Vector3& color = { 1.0f, 1.0f, 1.0f });
    void EmitMegaCylinder(const Vector3& emitterPos, const Vector3& color = { 1.0f, 1.0f, 1.0f });
    void EmitFirework(const Vector3& emitterPos, const Vector3& color = { 1.0f, 1.0f, 1.0f });
    void EmitFireworkTrail(const Vector3& emitterPos, const Vector3& color = { 1.0f, 1.0f, 1.0f });
    void EmitJetAfterburner(const Vector3& emitterPos, const Vector3& backDir);
    void EmitSkywritingFirework(const Vector3& emitterPos, const Vector3& color);
    void EmitSkywritingCloud(const Vector3& emitterPos);
    void EmitBossSmoke(const Vector3& emitterPos, int count = 4);
    void EmitColoredSmoke(
        const Vector3& emitterPos,
        int count,
        const Vector3& startColor,
        const Vector3& endColor,
        float speed = 22.0f,
        float scaleFactor = 1.0f,
        float upwardBias = 12.0f,
        float lifeScale = 1.0f,
        float spreadRadius = 2.5f,
        const Vector3& inheritVel = { 0.0f, 0.0f, 0.0f }
    );
    void BlowAwaySmoke(const Vector3& origin, float pushSpeed = 85.0f);
    void EmitRoarDroplets(const Vector3& mouthPos, const Vector3& forwardDir, int count = 14);
    void EmitSilkThread(const Vector3& startPos, const Vector3& endPos, float sag = 2.0f, float thickness = 0.42f, float lifeTime = 0.25f);
    void EmitMultiLayerExplosion(const Vector3& emitterPos, float scaleFactor = 1.0f);
    void EmitLSystemLightning(const Vector3& startPos, const Vector3& endPos, int depth, float scale, const Vector3& color);

private:
    // 個別のパーティクル生成用のヘルパー関数（自律オブジェクトプール用）
    Particle MakeNewParticle(
        int type,
        const Vector3& emitterPos,
        float cameraZ,
        const Vector3& fighterWorldPos,
        bool isBoosting,
        const Vector3& jetDirection = { 0.0f, 0.0f, 1.0f },
        float playerSpeed = 0.0f);

private:
    ID3D12Device* device_ = nullptr;
    std::mt19937 randomEngine_;

    // --- 通常/回転パーティクル (最大6000インスタンス) ---
    const uint32_t kNumInstances = 6000;
    Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource_;
    ParticleForGPU* instancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU_ = {};
    std::vector<Particle> particles_;

    // --- リングパーティクル (最大100インスタンス) ---
    const uint32_t kRingInstanceCount = 100;
    Microsoft::WRL::ComPtr<ID3D12Resource> ringInstancingResource_;
    ParticleForGPU* ringInstancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE ringInstancingSrvHandleGPU_ = {};
    std::vector<Particle> ringParticles_;

    // --- シリンダーパーティクル (最大50インスタンス) ---
    const uint32_t kCylinderInstanceCount = 50;
    Microsoft::WRL::ComPtr<ID3D12Resource> cylinderInstancingResource_;
    ParticleForGPU* cylinderInstancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE cylinderInstancingSrvHandleGPU_ = {};
    std::vector<Particle> cylinderParticles_;

    // --- 火事煙パーティクル (通常アルファブレンド・最大256インスタンス) ---
    const uint32_t kSmokeInstanceCount = 256;
    Microsoft::WRL::ComPtr<ID3D12Resource> smokeInstancingResource_;
    ParticleForGPU* smokeInstancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE smokeInstancingSrvHandleGPU_ = {};
    std::vector<Particle> smokeParticles_;
};