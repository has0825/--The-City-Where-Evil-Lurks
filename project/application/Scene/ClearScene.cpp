#include "ClearScene.h"
#include "SceneManager.h"
#include "WinApp.h"
#include "TextureManager.h"
#include "MathUtil.h"
#include "DirectXCommon.h"
#include <algorithm>
#include <cstdlib>
#include <numbers>

using namespace myEngine;

namespace {
constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kTwoPi = kPi * 2.0f;
constexpr float kHalfPi = kPi * 0.5f;
constexpr float kDegToRad = kPi / 180.0f;
constexpr float kFixedDeltaTime = 1.0f / 60.0f;
}

void ClearScene::Initialize() {
    // 前のシーンのリソースを即座に解放
    SceneManager::GetInstance()->ClearPreviousScene();

    input_ = Input::GetInstance();
    graphicsPipeline_ = GraphicsPipeline::GetInstance();
    DirectXCommon* dxCommon = DirectXCommon::GetInstance();
    ID3D12Device* device = dxCommon->GetDevice();

    // クリアカラーを夜空の色に設定
    dxCommon->SetClearColor(0.002f, 0.004f, 0.015f, 1.0f);

    camera_ = std::make_unique<Camera>(WinApp::kClientWidth, WinApp::kClientHeight);
    camera_->SetTranslate({ 0.0f, 0.0f, -40.0f });

    // テクスチャロード
    TextureManager::GetInstance()->LoadTexture("Clear/Clear.png");
    TextureManager::GetInstance()->LoadTexture("Player2/Player_basecolor.JPEG");
    TextureManager::GetInstance()->LoadTexture("test.dds"); // 環境マップ用
    TextureManager::GetInstance()->LoadTexture("dds/qwantani_night_puresky_2k.dds"); // 夜空環境マップ用
    TextureManager::GetInstance()->LoadTexture("circle2.png");
    TextureManager::GetInstance()->LoadTexture("gradationLine.png");
    TextureManager::GetInstance()->LoadTexture("text1.png");

    if (TextureManager::GetInstance()->GetMetaData("dds/qwantani_night_puresky_2k.dds").IsCubemap()) {
        playerEnvMapName_ = "dds/qwantani_night_puresky_2k.dds";
    } else {
        playerEnvMapName_ = "test.dds";
    }

    textureSrvHandle_ = TextureManager::GetInstance()->GetSrvHandleGPU("circle2.png");
    gradationSrvHandle_ = TextureManager::GetInstance()->GetSrvHandleGPU("gradationLine.png");
    textSrvHandle_ = TextureManager::GetInstance()->GetSrvHandleGPU("text1.png");

    // パーティクルマネージャーとモデルの初期化
    particleManager_ = std::make_unique<ParticleManager>();
    particleManager_->Initialize(device);

    particleModel_ = std::unique_ptr<Model>(Model::CreateParticleModel(device));
    ringModel_ = std::unique_ptr<Model>(Model::CreateRingModel(device));
    cylinderModel_ = std::unique_ptr<Model>(Model::CreateCylinderModel(device));

    // モデル読み込み
    clearModel_ = Model::LoadGLTF("Resources/Clear/Clear.obj", device);
    clearModel_->GetTransform().scale = { 0.4f, 0.4f, 0.4f }; // サイズを小さく
    clearModel_->GetTransform().rotate = { 0.0f, kPi, 0.0f };
    clearModel_->GetTransform().translate = { 0.0f, 0.0f, 20.0f }; // 遠く、中央付近に配置

    clearOnlyModel_ = Model::LoadGLTF("Resources/Clear/Clear_only.obj", device);
    if (clearOnlyModel_) {
        clearOnlyModel_->GetTransform() = clearModel_->GetTransform();
    }

    pushRtBannerSprite_ = Sprite::Create("Clear/push_rt_title.png", { 0.0f, 0.0f });
    padRtIconSprite_    = Sprite::Create("ui/pad_rt.png", { 0.0f, 0.0f });
    padRtRippleSprite_  = Sprite::Create("circle2.png", { 0.0f, 0.0f });

    // 背景を飛ぶプレイヤーモデルのロード（遠くの夜空を真っ直ぐ飛行し、風景に溶け込むように調整）
    playerModel_ = Model::LoadGLTF("Resources/Player2/Player.obj", device);
    if (playerModel_) {
        playerModel_->GetTransform().scale = { 2.2f, 2.2f, 2.2f };
        playerModel_->GetTransform().rotate = { 0.0f, kHalfPi, 0.0f }; // 右向き水平
        playerModel_->GetTransform().translate = { -95.0f, 8.5f, 75.0f }; // 遠くの奥空を飛行
        playerModel_->SetColor({ 0.58f, 0.66f, 0.84f, 1.0f });
        playerModel_->SetEnvironmentCoefficient(0.08f);
        playerModel_->SetLightingEnabled(true);
    }

    // 定数バッファの作成
    transformResource_ = CreateBufferResource(device, sizeof(TransformationMatrix));
    transformResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformData_));
    transformData_->WVP = MakeIdentity4x4();
    transformData_->World = MakeIdentity4x4();
    transformData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };

    playerTransformResource_ = CreateBufferResource(device, sizeof(TransformationMatrix));
    playerTransformResource_->Map(0, nullptr, reinterpret_cast<void**>(&playerTransformData_));
    playerTransformData_->WVP = MakeIdentity4x4();
    playerTransformData_->World = MakeIdentity4x4();
    playerTransformData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };

    directionalLightResource_ = CreateBufferResource(device, sizeof(DirectionalLight));
    directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));
    directionalLightData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
    directionalLightData_->direction = Normalize({ 0.0f, -1.0f, 1.0f });
    directionalLightData_->intensity = 1.0f;
    directionalLightData_->enableSpotLight = 0; // スポットライト無効
    directionalLightData_->enableNightEmissive = 0;
    directionalLightData_->numStreetLamps = 0;

    // プレイヤー専用夜空ライト（右上奥の月光＋花火爆発時の色照り返しスポットライト）
    playerLightResource_ = CreateBufferResource(device, sizeof(DirectionalLight));
    playerLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&playerLightData_));
    playerLightData_->color = { 0.44f, 0.58f, 0.94f, 1.0f };
    playerLightData_->direction = Normalize({ -0.55f, -0.45f, 0.70f });
    playerLightData_->intensity = 0.65f;
    playerLightData_->enableSpotLight = 1;
    playerLightData_->spotLightPos = { 0.0f, 0.0f, 20.0f };
    playerLightData_->spotLightDir = { 0.0f, -1.0f, 0.0f };
    playerLightData_->spotLightRange = 80.0f;
    playerLightData_->spotLightCosAngle = std::cos(75.0f * kDegToRad);
    playerLightData_->spotLightColor = { 1.0f, 0.8f, 0.4f };
    playerLightData_->spotLightIntensity = 0.0f;
    playerLightData_->enableNightEmissive = 0;
    playerLightData_->numStreetLamps = 0;

    cameraResource_ = CreateBufferResource(device, sizeof(CameraDataCB));
    cameraResource_->Map(0, nullptr, reinterpret_cast<void**>(&cameraDataCB_));
    cameraDataCB_->worldPosition = camera_->GetTransform().translate;

    // 夜空背景用定数バッファの作成
    nightSkyResource_ = CreateBufferResource(device, sizeof(NightSkyCB));
    nightSkyResource_->Map(0, nullptr, reinterpret_cast<void**>(&nightSkyData_));
    time_ = s_initialNightSkyTime_;
    s_initialNightSkyTime_ = 0.0f;
    nightSkyData_->time = time_;
    nightSkyData_->aspectRatio = static_cast<float>(WinApp::kClientWidth) / static_cast<float>(WinApp::kClientHeight);
    nightSkyData_->camYaw = 0.0f;
    nightSkyData_->camPitch = 0.0f;
    nightSkyData_->clearSkyBlend = 1.0f;
    nightSkyData_->padding[0] = 0.0f;
    nightSkyData_->padding[1] = 0.0f;
    nightSkyData_->padding[2] = 0.0f;

    isReturningToTitle_ = false;
    hasTriggeredStarFlash_ = false;
    clearStayTimer_ = 0.0f;
    returnTimer_ = 0.0f;
}

void ClearScene::Finalize() {
}

void ClearScene::Update() {
    const float kDeltaTime = kFixedDeltaTime;

    // ── 打ち上げ花火の生成・更新 ──
    fireworkSpawnTimer_ -= kDeltaTime;
    if (fireworkSpawnTimer_ <= 0.0f) {
        // 0.4秒〜1.0秒に1回打ち上げる
        fireworkSpawnTimer_ = 0.4f + static_cast<float>(rand()) / RAND_MAX * 0.6f;

        ActiveFirework fw;
        // 画面下部のランダムな位置から
        fw.position = {
            -26.0f + static_cast<float>(rand()) / RAND_MAX * 52.0f,
            -18.0f,
            12.0f + static_cast<float>(rand()) / RAND_MAX * 22.0f
        };
        // 上方へのランダムな速度（頂点付近で綺麗に減速して開くように調整）
        fw.velocity = {
            -2.5f + static_cast<float>(rand()) / RAND_MAX * 5.0f,
            20.0f + static_cast<float>(rand()) / RAND_MAX * 6.5f,
            -1.0f + static_cast<float>(rand()) / RAND_MAX * 2.0f
        };
        fw.timer = 0.0f;
        // 1.35秒〜1.85秒後（上昇が落ち着く頂点付近）で爆発
        fw.maxTime = 1.35f + static_cast<float>(rand()) / RAND_MAX * 0.50f;

        // 本物の花火らしい鮮やかな炎色反応パレット
        static const Vector3 kFireworkPalette[] = {
            { 1.00f, 0.22f, 0.26f }, // 紅 (ストロンチウム)
            { 0.20f, 0.95f, 0.48f }, // 翠 (バリウム)
            { 0.25f, 0.62f, 1.00f }, // 蒼 (銅)
            { 1.00f, 0.84f, 0.30f }, // 黄金 (ナトリウム/鉄)
            { 0.88f, 0.32f, 1.00f }, // 紫
            { 1.00f, 0.52f, 0.78f }, // 桜
            { 0.92f, 0.96f, 1.00f }, // 白銀 (マグネシウム)
            { 1.00f, 0.50f, 0.16f }, // 橙
        };
        int palIdx = rand() % (sizeof(kFireworkPalette) / sizeof(kFireworkPalette[0]));
        fw.color = kFireworkPalette[palIdx];

        activeFireworks_.push_back(fw);
    }

    // 花火の更新
    for (auto it = activeFireworks_.begin(); it != activeFireworks_.end(); ) {
        it->position.x += it->velocity.x * kDeltaTime;
        it->position.y += it->velocity.y * kDeltaTime;
        it->position.z += it->velocity.z * kDeltaTime;
        
        // 少し重力を受けて減速
        it->velocity.y -= 9.8f * kDeltaTime;

        // 軌跡の火の粉を放出
        if (particleManager_) {
            particleManager_->EmitFireworkTrail(it->position, it->color);
        }

        it->timer += kDeltaTime;
        if (it->timer >= it->maxTime) {
            // 頂点で爆発！
            if (particleManager_) {
                particleManager_->EmitFirework(it->position, it->color);
            }
            // プレイヤーへの花火の照り返しフラッシュを記録
            fireworkFlashPos_ = it->position;
            fireworkFlashColor_ = it->color;
            fireworkFlashTimer_ = 0.65f;

            it = activeFireworks_.erase(it);
        } else {
            ++it;
        }
    }

    // 行列更新
    Matrix4x4 worldMatrix = MakeAffineMatrix(clearModel_->GetTransform().scale, clearModel_->GetTransform().rotate, clearModel_->GetTransform().translate);
    Matrix4x4 viewMatrix = camera_->GetViewMatrix();
    Matrix4x4 projectionMatrix = camera_->GetProjectionMatrix();
    Matrix4x4 viewProj = Multiply(viewMatrix, projectionMatrix);
    Matrix4x4 wvpMatrix = Multiply(worldMatrix, viewProj);

    transformData_->World = worldMatrix;
    transformData_->WVP = wvpMatrix;

    // プレイヤーの更新（通常時は遠くの夜空を水平飛行、Space押下後は手前接近→遠くへ飛び去り→星輝き）
    time_ += kDeltaTime;
    const float kReturnDuration = 2.45f;
    if (isReturningToTitle_) {
        returnTimer_ += kDeltaTime;
    }

    if (playerModel_ && playerTransformData_) {
        if (!isReturningToTitle_) {
            // 11秒で遠くの空を左から右へ真っ直ぐ飛び去る
            float duration = 11.0f;
            float t = std::fmod(time_, duration) / duration;

            float startX = -95.0f;
            float endX = 95.0f;
            playerModel_->GetTransform().translate.x = startX + (endX - startX) * t;
            playerModel_->GetTransform().translate.y = 8.5f;
            playerModel_->GetTransform().translate.z = 75.0f;
            playerModel_->GetTransform().scale = { 2.2f, 2.2f, 2.2f };

            // 揺れをなくしてまっすぐ水平に飛行させる
            playerModel_->GetTransform().rotate.x = 0.0f;
            playerModel_->GetTransform().rotate.y = kHalfPi;
            playerModel_->GetTransform().rotate.z = 0.0f;

            // 機体尾部（左後ろ）からジェットアフターバーナー炎を噴射
            if (particleManager_) {
                Vector3 tailPos = {
                    playerModel_->GetTransform().translate.x - 1.8f,
                    playerModel_->GetTransform().translate.y,
                    playerModel_->GetTransform().translate.z
                };
                particleManager_->EmitJetAfterburner(tailPos, { -1.0f, 0.0f, 0.0f });
            }
        } else {
            const float kApproachEnd = 0.70f;
            const float kFlyAwayEnd = 1.85f;
            const Vector3 nearPos = { 0.0f, -2.5f, -12.0f };
            const Vector3 farPos = { 16.0f, 22.0f, 180.0f };

            Vector3 flyAwayDiff = {
                farPos.x - nearPos.x,
                farPos.y - nearPos.y,
                farPos.z - nearPos.z
            };
            Vector3 flyAwayDir = Normalize(flyAwayDiff);
            float flyAwayRotY = std::atan2(flyAwayDir.x, flyAwayDir.z);
            float flyAwayRotX = std::atan2(-flyAwayDir.y, std::sqrt(flyAwayDir.x * flyAwayDir.x + flyAwayDir.z * flyAwayDir.z));

            if (returnTimer_ < kApproachEnd) {
                // フェーズ1：画面手前にプレイヤーが大きく近づいてくる
                float u = std::clamp(returnTimer_ / kApproachEnd, 0.0f, 1.0f);
                float ease = u * u * (3.0f - 2.0f * u);
                Vector3 curPos = Lerp(returnStartPos_, nearPos, ease);
                playerModel_->GetTransform().translate = curPos;
                playerModel_->GetTransform().scale = { 2.2f, 2.2f, 2.2f };

                Vector3 appDiff = {
                    nearPos.x - returnStartPos_.x,
                    nearPos.y - returnStartPos_.y,
                    nearPos.z - returnStartPos_.z
                };
                Vector3 appDir = Normalize(appDiff);
                float appRotY = std::atan2(appDir.x, appDir.z);
                float appRotX = std::atan2(-appDir.y, std::sqrt(appDir.x * appDir.x + appDir.z * appDir.z));

                // 終盤(u > 0.55)にかけて奥向きへ大きく旋回を開始
                float turnT = std::clamp((u - 0.55f) / 0.45f, 0.0f, 1.0f);
                float easeTurn = turnT * turnT * (3.0f - 2.0f * turnT);

                float baseRotY = returnStartRot_.y;
                float d1 = appRotY - baseRotY;
                while (d1 < -kPi) d1 += kTwoPi;
                while (d1 > kPi) d1 -= kTwoPi;
                float midRotY = baseRotY + d1 * std::clamp(u * 2.0f, 0.0f, 1.0f);

                float d2 = flyAwayRotY - midRotY;
                while (d2 < -kPi) d2 += kTwoPi;
                while (d2 > kPi) d2 -= kTwoPi;

                playerModel_->GetTransform().rotate.y = midRotY + d2 * easeTurn;
                playerModel_->GetTransform().rotate.x = std::lerp(appRotX, flyAwayRotX, easeTurn);
                playerModel_->GetTransform().rotate.z = std::sin(u * kPi) * 0.65f;

                if (particleManager_) {
                    Vector3 curDir = (u < 0.7f) ? appDir : flyAwayDir;
                    Vector3 tailPos = {
                        curPos.x - curDir.x * 1.8f,
                        curPos.y - curDir.y * 1.8f,
                        curPos.z - curDir.z * 1.8f
                    };
                    particleManager_->EmitJetAfterburner(tailPos, { -curDir.x, -curDir.y, -curDir.z });
                }
            } else if (returnTimer_ < kFlyAwayEnd) {
                // フェーズ2：遠くの夜空へ加速しながら飛び去り、小さくなっていく
                float u = std::clamp((returnTimer_ - kApproachEnd) / (kFlyAwayEnd - kApproachEnd), 0.0f, 1.0f);
                float easeFly = u * u * (0.4f + 0.6f * u);
                Vector3 curPos = Lerp(nearPos, farPos, easeFly);
                playerModel_->GetTransform().translate = curPos;

                // 遠ざかるにつれて星の一粒のように小さくなる
                float scaleT = std::clamp((u - 0.65f) / 0.35f, 0.0f, 1.0f);
                float s = std::lerp(2.2f, 0.12f, scaleT);
                playerModel_->GetTransform().scale = { s, s, s };

                playerModel_->GetTransform().rotate.x = flyAwayRotX;
                playerModel_->GetTransform().rotate.y = flyAwayRotY;
                playerModel_->GetTransform().rotate.z = easeFly * kTwoPi; // 1回転ロールしながら飛び去る

                if (particleManager_) {
                    Vector3 tailPos = {
                        curPos.x - flyAwayDir.x * (1.8f * (s / 2.2f)),
                        curPos.y - flyAwayDir.y * (1.8f * (s / 2.2f)),
                        curPos.z - flyAwayDir.z * (1.8f * (s / 2.2f))
                    };
                    particleManager_->EmitJetAfterburner(tailPos, { -flyAwayDir.x, -flyAwayDir.y, -flyAwayDir.z });
                }
            } else {
                // フェーズ3：遠くで「キラン」と星のように輝く
                playerModel_->GetTransform().translate = farPos;
                playerModel_->GetTransform().scale = { 0.0f, 0.0f, 0.0f };
                if (!hasTriggeredStarFlash_) {
                    hasTriggeredStarFlash_ = true;
                    if (particleManager_) {
                        particleManager_->EmitWhiteCross(farPos, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f });
                        particleManager_->EmitCustomSparks(farPos, 45.0f, 18, { 0.90f, 0.95f, 1.0f }, 0.0f);
                    }
                }
            }
        }

        Matrix4x4 playerWorldMatrix = MakeAffineMatrix(playerModel_->GetTransform().scale, playerModel_->GetTransform().rotate, playerModel_->GetTransform().translate);
        Matrix4x4 playerWvpMatrix = Multiply(playerWorldMatrix, viewProj);
        playerTransformData_->World = playerWorldMatrix;
        playerTransformData_->WVP = playerWvpMatrix;

        // プレイヤーへの花火照り返しスポットライト更新
        if (playerLightData_) {
            if (fireworkFlashTimer_ > 0.0f) {
                fireworkFlashTimer_ = (std::max)(0.0f, fireworkFlashTimer_ - kDeltaTime);
                float flashRatio = fireworkFlashTimer_ / 0.65f;
                Vector3 toPlayer = {
                    playerModel_->GetTransform().translate.x - fireworkFlashPos_.x,
                    playerModel_->GetTransform().translate.y - fireworkFlashPos_.y,
                    playerModel_->GetTransform().translate.z - fireworkFlashPos_.z
                };
                playerLightData_->spotLightPos = fireworkFlashPos_;
                playerLightData_->spotLightDir = Normalize(toPlayer);
                playerLightData_->spotLightColor = fireworkFlashColor_;
                playerLightData_->spotLightIntensity = 3.2f * flashRatio * flashRatio;
            } else {
                playerLightData_->spotLightIntensity = 0.0f;
            }
        }
    }

    // パーティクルマネージャーの更新
    if (particleManager_) {
        particleManager_->Update(
            viewProj,
            camera_->GetBillboardMatrix(),
            kDeltaTime,
            camera_->GetTransform().translate.z,
            { 0,0,0 },
            false,
            false,
            0,
            { 0,0,0 }
        );
    }

    cameraDataCB_->worldPosition = camera_->GetTransform().translate;
    if (nightSkyData_) {
        nightSkyData_->time = time_;
    }

    clearStayTimer_ += kDeltaTime;

    // スペースキーまたはRTで「手前接近→遠くへ飛び去り→星輝き」演出を開始
    if (!isReturningToTitle_ && (input_->IsKeyTriggered(DIK_SPACE) || input_->IsRightTriggerTriggered())) {
        if (playerModel_) {
            isReturningToTitle_ = true;
            hasTriggeredStarFlash_ = false;
            returnTimer_ = 0.0f;
            Vector3 curPos = playerModel_->GetTransform().translate;
            // 画面外にいた場合は画面内の奥寄りから登場させる
            if (curPos.x < -38.0f || curPos.x > 38.0f) {
                returnStartPos_ = { -24.0f, 8.5f, 75.0f };
                returnStartRot_ = { 0.0f, kHalfPi, 0.0f };
            } else {
                returnStartPos_ = curPos;
                returnStartRot_ = playerModel_->GetTransform().rotate;
            }
        } else {
            if (particleManager_) {
                particleManager_->Clear();
            }
            activeFireworks_.clear();
            SceneManager::GetInstance()->ChangeScene("TITLE");
            return;
        }
    }

    // 接近・星輝き演出完了後にタイトルへ遷移
    if (isReturningToTitle_ && returnTimer_ >= kReturnDuration) {
        if (particleManager_) {
            particleManager_->Clear();
        }
        activeFireworks_.clear();
        SceneManager::GetInstance()->ChangeScene("TITLE");
        return;
    }
}

void ClearScene::Draw() {
    ID3D12GraphicsCommandList* commandList = DirectXCommon::GetInstance()->GetCommandList();

    // ── 夜空背景の描画 (最背面・深度テストなし) ──
    if (graphicsPipeline_ && graphicsPipeline_->GetNightSkyPipelineState() && graphicsPipeline_->GetNightSkyRootSignature()) {
        commandList->SetPipelineState(graphicsPipeline_->GetNightSkyPipelineState());
        commandList->SetGraphicsRootSignature(graphicsPipeline_->GetNightSkyRootSignature());
        commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        if (nightSkyResource_) {
            commandList->SetGraphicsRootConstantBufferView(0, nightSkyResource_->GetGPUVirtualAddress());
        }
        commandList->DrawInstanced(3, 1, 0, 0);
    }

    // デスクリプタヒープのセット
    ID3D12DescriptorHeap* modelHeaps[] = { TextureManager::GetInstance()->GetSrvHeap() };
    commandList->SetDescriptorHeaps(1, modelHeaps);

    if (graphicsPipeline_ && graphicsPipeline_->GetObject3dPipelineState() && graphicsPipeline_->GetObject3dRootSignature()) {
        commandList->SetPipelineState(graphicsPipeline_->GetObject3dPipelineState());
        commandList->SetGraphicsRootSignature(graphicsPipeline_->GetObject3dRootSignature());

        // 行列、ライト、カメラの定数バッファをセット
        if (transformResource_) commandList->SetGraphicsRootConstantBufferView(1, transformResource_->GetGPUVirtualAddress());
        if (directionalLightResource_) commandList->SetGraphicsRootConstantBufferView(4, directionalLightResource_->GetGPUVirtualAddress());
        if (cameraResource_) commandList->SetGraphicsRootConstantBufferView(5, cameraResource_->GetGPUVirtualAddress());

        const bool isPadConnected = (input_ && input_->IsControllerConnected());
        Model* activeClearModel = (isPadConnected && clearOnlyModel_) ? clearOnlyModel_.get() : clearModel_.get();
        if (activeClearModel) {
            activeClearModel->DrawModel(
                commandList,
                TextureManager::GetInstance()->GetSrvHandleGPU("Clear/Clear.png"),
                TextureManager::GetInstance()->GetSrvHandleGPU("test.dds")
            );
        }

        // ── プレイヤーモデルの描画（夜空専用ライト＆夜空環境マップ） ──
        if (playerTransformResource_) commandList->SetGraphicsRootConstantBufferView(1, playerTransformResource_->GetGPUVirtualAddress());
        if (playerLightResource_) commandList->SetGraphicsRootConstantBufferView(4, playerLightResource_->GetGPUVirtualAddress());
        if (playerModel_ && !(isReturningToTitle_ && hasTriggeredStarFlash_)) {
            playerModel_->DrawModel(
                commandList,
                TextureManager::GetInstance()->GetSrvHandleGPU("Player2/Player_basecolor.JPEG"),
                TextureManager::GetInstance()->GetSrvHandleGPU(playerEnvMapName_)
            );
        }

        // ── パーティクルの描画 (花火専用ソフトグロー加算合成パイプライン) ──
        if (particleManager_ && graphicsPipeline_ && graphicsPipeline_->GetRootSignature()) {
            commandList->SetGraphicsRootSignature(graphicsPipeline_->GetRootSignature());
            commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

            ID3D12PipelineState* fwPso = graphicsPipeline_->GetFireworkParticlePipelineState();
            if (!fwPso) {
                fwPso = graphicsPipeline_->GetPipelineState(kBlendModeAdd);
            }
            if (fwPso) {
                commandList->SetPipelineState(fwPso);
                
                particleManager_->Draw(
                    commandList,
                    particleModel_.get(),
                    ringModel_.get(),
                    cylinderModel_.get(),
                    textureSrvHandle_,
                    gradationSrvHandle_,
                    textSrvHandle_
                );
            }
        }
    }

    // ── コントローラー接続時：画面下部に「PRESS [動くRTボタン] TO TITLE」を描画 ──
    if (input_ && input_->IsControllerConnected() && !isReturningToTitle_ &&
        graphicsPipeline_ && graphicsPipeline_->GetSpriteRootSignature() && graphicsPipeline_->GetSpritePipelineState()) {
        commandList->SetGraphicsRootSignature(graphicsPipeline_->GetSpriteRootSignature());
        commandList->SetPipelineState(graphicsPipeline_->GetSpritePipelineState());

        const float clientW = static_cast<float>(WinApp::kClientWidth);
        const float clientH = static_cast<float>(WinApp::kClientHeight);
        const float halfClientW = clientW * 0.5f;
        const float halfClientH = clientH * 0.5f;
        Matrix4x4 projectionSprite = MakeOrthographicMatrix(-halfClientW, halfClientH, halfClientW, -halfClientH, 0.0f, 100.0f);
        Matrix4x4 viewProjSprite = Multiply(MakeIdentity4x4(), projectionSprite);

        const float pushY = -halfClientH + 115.0f;
        float pulseAlpha = 0.72f + 0.28f * std::sin(clearStayTimer_ * 2.6f);
        if (pushRtBannerSprite_) {
            const float bannerW = 540.0f;
            const float bannerH = bannerW * (84.0f / 720.0f);
            pushRtBannerSprite_->DrawCentered(commandList, viewProjSprite, 0.0f, pushY, bannerW, bannerH, 0.0f, { 1.0f, 1.0f, 1.0f, pulseAlpha });
        }

        // 共通UIヘルパーによる押し込み＆波紋アニメーション付きRTボタン描画
        Sprite::DrawAnimatedRtPrompt(
            commandList, viewProjSprite,
            padRtIconSprite_.get(), padRtRippleSprite_.get(),
            0.0f, pushY, clearStayTimer_, 1.0f,
            input_->GetRightTrigger(), input_->IsRightTriggerPressed());
    }
}
