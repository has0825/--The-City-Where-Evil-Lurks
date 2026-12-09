#pragma once
#include "BaseScene.h"
#include "Input.h"
#include "Model.h"
#include "Camera.h"
#include "GraphicsPipeline.h"
#include "D3D12Util.h"
#include "DataTypes.h"
#include "Sprite.h"
#include "PostProcess.h"
#include <memory>
#include <wrl.h>

/// <summary>
/// ゲームオーバー画面の演出表示およびリスタート／タイトル遷移を管理するシーンクラス。
/// </summary>
class GameOverScene : public myEngine::BaseScene {
public:
    /// <summary>
    /// ゲームオーバーシーンの初期化・終了・更新・描画を行います。
    /// </summary>
    void Initialize() override;
    void Finalize() override;
    void Update() override;
    void Draw() override;

private:
    myEngine::Input* input_ = nullptr;
    myEngine::GraphicsPipeline* graphicsPipeline_ = nullptr;
    std::unique_ptr<myEngine::Camera> camera_;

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

    // プレイヤーモデル描画用
    std::unique_ptr<myEngine::Model> playerModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> playerTransformResource_;
    myEngine::TransformationMatrix* playerTransformData_ = nullptr;

    // 床モデル描画用
    std::unique_ptr<myEngine::Model> floorModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> floorTransformResource_;
    myEngine::TransformationMatrix* floorTransformData_ = nullptr;

    // 白フラッシュ用スプライト
    std::unique_ptr<myEngine::Sprite> whiteFlashSprite_;

    // 統一2D UIスプライト（GameOverロゴ、左右選択ボタン、下部PushSpace案内、カーソル）
    std::unique_ptr<myEngine::Sprite> gameOverLogoSprite_;
    std::unique_ptr<myEngine::Sprite> pushSpaceSprite_;
    std::unique_ptr<myEngine::Sprite> pushRtSprite_;
    std::unique_ptr<myEngine::Sprite> padRtIconSprite_;
    std::unique_ptr<myEngine::Sprite> padRtRippleSprite_;
    std::unique_ptr<myEngine::Sprite> restartSprite_;
    std::unique_ptr<myEngine::Sprite> titleSprite_;
    std::unique_ptr<myEngine::Sprite> selectArrowSprites_[4];

    /// <summary>
    /// メニュー選択項目種別。
    /// </summary>
    enum class Selection {
        kRestart,
        kTitlehe
    } selection_ = Selection::kRestart;

    /// <summary>
    /// ゲームオーバー後の画面遷移状態。
    /// </summary>
    enum class TransitionPhase {
        kNone,
        kToTitle,
        kToRestart
    } transitionPhase_ = TransitionPhase::kNone;

    float transitionTimer_ = 0.0f;
    float animTimer_ = 0.0f;
    const float kTransitionTime = 1.0f;

    /// <summary>
    /// 砂嵐ポストプロセス用の定数バッファ構造体。
    /// </summary>
    struct RandomParameter {
        float time;
        float noiseScale;
        float noiseStrength;
        float isColorNoise;
        float isMultiplyNoise;
        float padding[3];
    };
    std::unique_ptr<myEngine::PostProcess> postProcess_;
    Microsoft::WRL::ComPtr<ID3D12Resource> randomParamResource_;
    RandomParameter* randomParamData_ = nullptr;
    float staticClearTimer_ = 0.0f;
    float staticNoiseTime_ = 0.0f;
    static constexpr float kStaticClearDuration = 1.65f; // 1.65秒かけて砂嵐が徐々に晴れる
};
