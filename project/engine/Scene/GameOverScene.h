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

// ゲームオーバーシーン
class GameOverScene : public BaseScene {
public:
    void Initialize() override;
    void Finalize() override;
    void Update() override;
    void Draw() override;

private:
    Input* input_ = nullptr;
    GraphicsPipeline* graphicsPipeline_ = nullptr;
    std::unique_ptr<Camera> camera_;
    std::unique_ptr<Model> gameOverModel_;

    Microsoft::WRL::ComPtr<ID3D12Resource> transformResource_;
    TransformationMatrix* transformData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
    DirectionalLight* directionalLightData_ = nullptr;

    struct CameraDataCB {
        Vector3 worldPosition;
        float padding;
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> cameraResource_;
    CameraDataCB* cameraDataCB_ = nullptr;

    // プレイヤーモデル描画用
    std::unique_ptr<Model> playerModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> playerTransformResource_;
    TransformationMatrix* playerTransformData_ = nullptr;

    // 床モデル描画用
    std::unique_ptr<Model> floorModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> floorTransformResource_;
    TransformationMatrix* floorTransformData_ = nullptr;

    // 選択UI用モデル
    std::unique_ptr<Model> titleheModel_;
    std::unique_ptr<Model> restartModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> titleheTransformResource_;
    TransformationMatrix* titleheTransformData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> restartTransformResource_;
    TransformationMatrix* restartTransformData_ = nullptr;

    // 白フラッシュ用スプライト
    std::unique_ptr<Sprite> whiteFlashSprite_;

    // 統一2D UIスプライト（GameOverロゴ、左右選択ボタン、下部PushSpace案内、カーソル）
    std::unique_ptr<Sprite> gameOverLogoSprite_;
    std::unique_ptr<Sprite> pushSpaceSprite_;
    std::unique_ptr<Sprite> restartSprite_;
    std::unique_ptr<Sprite> titleSprite_;
    std::unique_ptr<Sprite> selectArrowSprites_[4];

    // 選択状態と遷移用変数
    enum class Selection {
        kRestart,
        kTitlehe
    } selection_ = Selection::kRestart;

    enum class TransitionPhase {
        kNone,
        kToTitle,
        kToRestart
    } transitionPhase_ = TransitionPhase::kNone;

    float transitionTimer_ = 0.0f;
    float animTimer_ = 0.0f;
    const float kTransitionTime = 1.0f;

    // ── テレビ砂嵐（TV Static）から徐々に明けてGameOver画面になる演出用 ──
    struct RandomParameter {
        float time;
        float noiseScale;
        float noiseStrength;
        float isColorNoise;
        float isMultiplyNoise;
        float padding[3];
    };
    std::unique_ptr<PostProcess> postProcess_;
    Microsoft::WRL::ComPtr<ID3D12Resource> randomParamResource_;
    RandomParameter* randomParamData_ = nullptr;
    float staticClearTimer_ = 0.0f;
    float staticNoiseTime_ = 0.0f;
    static constexpr float kStaticClearDuration = 1.65f; // 1.65秒かけて砂嵐が徐々に晴れる
};
