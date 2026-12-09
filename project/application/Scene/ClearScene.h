#pragma once
#include "BaseScene.h"
#include "Input.h"
#include "Model.h"
#include "Camera.h"
#include "GraphicsPipeline.h"
#include "D3D12Util.h"
#include "DataTypes.h"
#include "ParticleManager.h"
#include "Sprite.h"
#include <memory>
#include <wrl.h>
#include <vector>

/// <summary>
/// ゲームクリア時の演出・花火パーティクル・タイトル帰還処理を管理するシーンクラス。
/// </summary>
class ClearScene : public myEngine::BaseScene {
public:
    /// <summary>
    /// クリアシーンの初期化・終了・更新・描画を行います。
    /// </summary>
    void Initialize() override;
    void Finalize() override;
    void Update() override;
    void Draw() override;

    /// <summary>
    /// 撃破演出の空パンアップから背景の夜空・雲時間をシームレスに引き継ぎます。
    /// </summary>
    static void SetInitialNightSkyTime(float t) { s_initialNightSkyTime_ = t; }

private:
    myEngine::Input* input_ = nullptr;
    myEngine::GraphicsPipeline* graphicsPipeline_ = nullptr;
    std::unique_ptr<myEngine::Camera> camera_;
    std::unique_ptr<myEngine::Model> clearModel_;
    std::unique_ptr<myEngine::Model> clearOnlyModel_; // コントローラー接続時用（「CLEAR」文字のみ）
    std::unique_ptr<myEngine::Sprite> pushRtBannerSprite_;
    std::unique_ptr<myEngine::Sprite> padRtIconSprite_;
    std::unique_ptr<myEngine::Sprite> padRtRippleSprite_;

    Microsoft::WRL::ComPtr<ID3D12Resource> transformResource_;
    myEngine::TransformationMatrix* transformData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
    myEngine::DirectionalLight* directionalLightData_ = nullptr;

    /// <summary>
    /// カメラワールド座標用の定数バッファ構造体。
    /// </summary>
    struct CameraDataCB {
        myEngine::Vector3 worldPosition;
        float padding;
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> cameraResource_;
    CameraDataCB* cameraDataCB_ = nullptr;

    // パーティクル管理用
    std::unique_ptr<myEngine::ParticleManager> particleManager_;
    std::unique_ptr<myEngine::Model> particleModel_;
    std::unique_ptr<myEngine::Model> ringModel_;
    std::unique_ptr<myEngine::Model> cylinderModel_;
    D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle_{};
    D3D12_GPU_DESCRIPTOR_HANDLE gradationSrvHandle_{};
    D3D12_GPU_DESCRIPTOR_HANDLE textSrvHandle_{};

    /// <summary>
    /// 打ち上げ花火1発分の状態データ構造体。
    /// </summary>
    struct ActiveFirework {
        myEngine::Vector3 position;
        myEngine::Vector3 velocity;
        float timer;
        float maxTime;
        myEngine::Vector3 color;
    };
    std::vector<ActiveFirework> activeFireworks_;
    float fireworkSpawnTimer_ = 0.0f;

    // 背景飛行プレイヤー用モデル
    std::unique_ptr<myEngine::Model> playerModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> playerTransformResource_;
    myEngine::TransformationMatrix* playerTransformData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> playerLightResource_;
    myEngine::DirectionalLight* playerLightData_ = nullptr;
    std::string playerEnvMapName_ = "test.dds";
    float time_ = 0.0f;

    // タイトル遷移時のプレイヤー演出用
    bool isReturningToTitle_ = false;
    bool hasTriggeredStarFlash_ = false;
    float clearStayTimer_ = 0.0f;
    float returnTimer_ = 0.0f;
    myEngine::Vector3 returnStartPos_{};
    myEngine::Vector3 returnStartRot_{};

    // 花火爆発のプレイヤーへの照り返し演出用
    myEngine::Vector3 fireworkFlashPos_ = { 0.0f, 0.0f, 20.0f };
    myEngine::Vector3 fireworkFlashColor_ = { 1.0f, 0.8f, 0.4f };
    float fireworkFlashTimer_ = 0.0f;

    /// <summary>
    /// 夜空背景シェーダ用の定数バッファ構造体。
    /// </summary>
    struct NightSkyCB {
        float time;
        float aspectRatio;
        float camYaw;
        float camPitch;
        float clearSkyBlend;
        float padding[3];
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> nightSkyResource_;
    NightSkyCB* nightSkyData_ = nullptr;
    static inline float s_initialNightSkyTime_ = 0.0f;
};
