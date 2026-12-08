#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <vector>
#include <random>
#include "DataTypes.h" // Matrix4x4やVector3などの定義が含まれるヘッダー
#include "Model.h"

namespace myEngine {

/// <summary>各種パーティクルエフェクトの生成・更新・インスタンシング描画を管理するクラス。</summary>
class ParticleManager {
public:
    /// <summary>GPU転送用パーティクルインスタンスデータ構造体。</summary>
    struct ParticleForGPU {
        Matrix4x4 WVP;
        Matrix4x4 World;
        Vector4 color;
        Matrix4x4 uvTransform;
    };

    /// <summary>CPU側で管理するパーティクル1粒分の状態構造体。</summary>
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
        
        /// <summary>パーティクルポリゴンの描画種別。</summary>
        enum class Type {
            kBillboard, // ビルボード板ポリゴン
            kRotation,  // 任意の回転板ポリゴン
        } type;
    };

    /// <summary>インスタンシング用リソースとSRVを初期化する。</summary>
    void Initialize(ID3D12Device* device);
    
    /// <summary>全パーティクルの物理更新とGPU用バッファへの転送を行う。</summary>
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
        
    /// <summary>通常・リング・シリンダーパーティクルを一括描画する。</summary>
    void Draw(
        ID3D12GraphicsCommandList* commandList,
        Model* particleModel,
        Model* ringModel,
        Model* cylinderModel,
        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE gradationSrvHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE textSrvHandle);

    /// <summary>煙パーティクルを通常アルファブレンドで描画する。</summary>
    void DrawSmoke(
        ID3D12GraphicsCommandList* commandList,
        Model* particleModel,
        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle);

    /// <summary>邪悪なオーラパーティクルを専用ブレンドで描画する。</summary>
    void DrawEvilAura(
        ID3D12GraphicsCommandList* commandList,
        Model* particleModel,
        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle);

    /// <summary>ヒット時の火花エフェクトを発生させる。</summary>
    void EmitHit(const Vector3& emitterPos);

    /// <summary>リング状の衝撃波エフェクトを発生させる。</summary>
    void EmitRing(const Vector3& emitterPos, const Vector3& color = { 1.0f, 0.5f, 0.1f });

    /// <summary>シリンダー状のエネルギーエフェクトを発生させる。</summary>
    void EmitCylinder(const Vector3& emitterPos, const Vector3& color = { 1.0f, 0.5f, 0.1f });

    /// <summary>発生元から目標へ向かうレーザー糸状エフェクトを発生させる。</summary>
    void EmitLaserThread(const Vector3& emitterPos, const Vector3& targetPos);
    
    /// <summary>炎エフェクトを発生させる。</summary>
    void EmitFlame(const Vector3& emitterPos, float speed, int count, const Vector3& color);

    /// <summary>電撃エフェクトを発生させる。</summary>
    void EmitLightning(const Vector3& emitterPos, float speed, int count, const Vector3& color);

    /// <summary>斬撃エフェクトを発生させる。</summary>
    void EmitSlash(const Vector3& emitterPos, float speed, int count, const Vector3& color);

    /// <summary>重力渦の吸い込みエフェクトを発生させる。</summary>
    void EmitGravityVortex(const Vector3& emitterPos, float speed, int count, const Vector3& color);

    /// <summary>重力放出の拡散エフェクトを発生させる。</summary>
    void EmitGravityOut(const Vector3& emitterPos, int count, const Vector3& color);

    /// <summary>重力パラメータ付きのカスタム火花エフェクトを発生させる。</summary>
    void EmitCustomSparks(const Vector3& emitterPos, float speed, int count, const Vector3& color, float gravity);

    /// <summary>氷結エフェクトを発生させる。</summary>
    void EmitGlacial(const Vector3& emitterPos, float speed, int count, const Vector3& color);

    /// <summary>デジタルグリッチエフェクトを発生させる。</summary>
    void EmitDigitalGlitch(const Vector3& emitterPos, float speed, int count, const Vector3& color);

    /// <summary>旋風・風圧エフェクトを発生させる。</summary>
    void EmitAeroWind(const Vector3& emitterPos, float speed, int count, const Vector3& color);

    /// <summary>聖光エフェクトを発生させる。</summary>
    void EmitHolyLight(const Vector3& emitterPos, float speed, int count, const Vector3& color);

    /// <summary>混沌・虚無エフェクトを発生させる。</summary>
    void EmitChaosVoid(const Vector3& emitterPos, float speed, int count, const Vector3& color);

    /// <summary>白い十字閃光エフェクトを発生させる。</summary>
    void EmitWhiteCross(const Vector3& emitterPos, const Vector3& right = { 1.0f, 0.0f, 0.0f }, const Vector3& up = { 0.0f, 1.0f, 0.0f });

    /// <summary>すべての生存パーティクルをクリアする。</summary>
    void Clear();

    /// <summary>大型リング衝撃波エフェクトを発生させる。</summary>
    void EmitMegaRing(const Vector3& emitterPos, const Vector3& color = { 1.0f, 1.0f, 1.0f });

    /// <summary>大型シリンダーエフェクトを発生させる。</summary>
    void EmitMegaCylinder(const Vector3& emitterPos, const Vector3& color = { 1.0f, 1.0f, 1.0f });

    /// <summary>花火の開花エフェクトを発生させる。</summary>
    void EmitFirework(const Vector3& emitterPos, const Vector3& color = { 1.0f, 1.0f, 1.0f });

    /// <summary>花火の打ち上げ軌跡エフェクトを発生させる。</summary>
    void EmitFireworkTrail(const Vector3& emitterPos, const Vector3& color = { 1.0f, 1.0f, 1.0f });

    /// <summary>ジェット機のアフターバーナー噴射エフェクトを発生させる。</summary>
    void EmitJetAfterburner(const Vector3& emitterPos, const Vector3& backDir);

    /// <summary>スカイライティング用の花火エフェクトを発生させる。</summary>
    void EmitSkywritingFirework(const Vector3& emitterPos, const Vector3& color);

    /// <summary>スカイライティング用の雲スモークエフェクトを発生させる。</summary>
    void EmitSkywritingCloud(const Vector3& emitterPos);

    /// <summary>ボス用の煙エフェクトを発生させる。</summary>
    void EmitBossSmoke(const Vector3& emitterPos, int count = 4);

    /// <summary>色変化や速度・広がりを指定してカラー煙エフェクトを発生させる。</summary>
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

    /// <summary>邪悪なオーラエフェクトを発生させる。</summary>
    void EmitEvilAura(
        const Vector3& emitterPos,
        int count = 3,
        float scaleFactor = 1.0f,
        float spreadRadius = 4.5f,
        const Vector3& inheritVel = { 0.0f, 0.0f, 0.0f }
    );

    /// <summary>指定座標を中心に周囲の煙パーティクルを吹き飛ばす。</summary>
    void BlowAwaySmoke(const Vector3& origin, float pushSpeed = 85.0f);

    /// <summary>咆哮時の飛沫エフェクトを発生させる。</summary>
    void EmitRoarDroplets(const Vector3& mouthPos, const Vector3& forwardDir, int count = 14);

    /// <summary>2点間にたわみを持つ絹糸エフェクトを発生させる。</summary>
    void EmitSilkThread(const Vector3& startPos, const Vector3& endPos, float sag = 2.0f, float thickness = 0.42f, float lifeTime = 0.25f);

    /// <summary>多層爆発エフェクトを発生させる。</summary>
    void EmitMultiLayerExplosion(const Vector3& emitterPos, float scaleFactor = 1.0f);

    /// <summary>L-Systemを用いた分岐稲妻エフェクトを発生させる。</summary>
    void EmitLSystemLightning(const Vector3& startPos, const Vector3& endPos, int depth, float scale, const Vector3& color);

private:
    /// <summary>自律オブジェクトプール用に個別パーティクルを新規生成する。</summary>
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

    // --- 通常/回転パーティクル (最大2000インスタンス・生存分のみ描画) ---
    const uint32_t kNumInstances = 2000;
    Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource_;
    ParticleForGPU* instancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU_ = {};
    std::vector<Particle> particles_;
    uint32_t activeParticleCount_ = 0;

    // --- リングパーティクル (最大100インスタンス・生存分のみ描画) ---
    const uint32_t kRingInstanceCount = 100;
    Microsoft::WRL::ComPtr<ID3D12Resource> ringInstancingResource_;
    ParticleForGPU* ringInstancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE ringInstancingSrvHandleGPU_ = {};
    std::vector<Particle> ringParticles_;
    uint32_t activeRingCount_ = 0;

    // --- シリンダーパーティクル (最大50インスタンス・生存分のみ描画) ---
    const uint32_t kCylinderInstanceCount = 50;
    Microsoft::WRL::ComPtr<ID3D12Resource> cylinderInstancingResource_;
    ParticleForGPU* cylinderInstancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE cylinderInstancingSrvHandleGPU_ = {};
    std::vector<Particle> cylinderParticles_;
    uint32_t activeCylinderCount_ = 0;

    // --- 火事煙パーティクル (通常アルファブレンド・最大256インスタンス・生存分のみ描画) ---
    const uint32_t kSmokeInstanceCount = 256;
    Microsoft::WRL::ComPtr<ID3D12Resource> smokeInstancingResource_;
    ParticleForGPU* smokeInstancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE smokeInstancingSrvHandleGPU_ = {};
    std::vector<Particle> smokeParticles_;
    uint32_t activeSmokeCount_ = 0;

    // --- 邪悪なオーラパーティクル (最大64インスタンス・生存分のみ描画) ---
    const uint32_t kEvilAuraInstanceCount = 64;
    Microsoft::WRL::ComPtr<ID3D12Resource> evilAuraInstancingResource_;
    ParticleForGPU* evilAuraInstancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE evilAuraInstancingSrvHandleGPU_ = {};
    std::vector<Particle> evilAuraParticles_;
    uint32_t activeEvilAuraCount_ = 0;
};

} // namespace myEngine
