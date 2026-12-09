#include "TitleScene.h"
#include "SceneManager.h"
#include "WinApp.h"
#include "TextureManager.h"
#include "MathUtil.h"
#include "DirectXCommon.h"
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

using namespace myEngine;

void TitleScene::Initialize() {
    // 前のシーンのリソースを即座に解放
    SceneManager::GetInstance()->ClearPreviousScene();

    inputDelay_ = 24; // 起動時等の誤トリガーを防ぐため、開始時はディレイを設ける
    isTransitioningToGame_ = false;
    transitionTimer_ = 0.0f;
    titleAnimTimer_ = 0.0f;

    input_ = Input::GetInstance();
    graphicsPipeline_ = GraphicsPipeline::GetInstance();
    DirectXCommon* dxCommon = DirectXCommon::GetInstance();
    ID3D12Device* device = dxCommon->GetDevice();

    // TextureManagerの初期化 (起動時に最初のシーンとなるため必須)
    TextureManager::GetInstance()->Initialize(device, "Resources/");

    // 背景用ゲームプレイシーンの初期化
    gameplayScene_ = std::make_unique<GamePlayScene>();
    gameplayScene_->SetTitleMode(true);
    gameplayScene_->Initialize();

    camera_ = std::make_unique<Camera>(WinApp::kClientWidth, WinApp::kClientHeight);
    camera_->SetTranslate({ 0.0f, 0.0f, -40.0f });
    camera_->Update();

    // テクスチャロード
    TextureManager::GetInstance()->LoadTexture("Title/white1x1.png");
    TextureManager::GetInstance()->LoadTexture("Title/spider_emblem.png");
    TextureManager::GetInstance()->LoadTexture("Title/title_logo.png");
    TextureManager::GetInstance()->LoadTexture("Title/push_space.png");
    TextureManager::GetInstance()->LoadTexture("Title/push_rt.png");
    TextureManager::GetInstance()->LoadTexture("circle2.png");
    TextureManager::GetInstance()->LoadTexture("test.dds"); // 環境マップ用

    // ── 3Dタイトルモデル（4層マルチレイヤー構造）の読み込み ──
    // 背景の中央〜下部に映るプレイヤー自機を一切隠さないよう、画面上部（Y=6.4f）に配置
    // 1. メイン前面文字（暗く重厚な黒鉄〜暗黒血紅色）
    titleModel_ = Model::LoadGLTF("Resources/Title/Title.obj", device);
    if (titleModel_) {
        titleModel_->SetColor({ 0.14f, 0.025f, 0.035f, 1.0f });
        titleModel_->SetLightingEnabled(true);
        titleModel_->SetEnvironmentCoefficient(0.06f);
        titleModel_->GetTransform().scale = { 5.2f, 5.2f, 4.4f };
        titleModel_->GetTransform().rotate = { 0.0f, 0.0f, 0.0f };
        titleModel_->GetTransform().translate = { 0.0f, 6.4f, 20.0f };
    }

    // 2. 燻し銀・ダークブロンズのリム縁取り層
    titleRimModel_ = Model::LoadGLTF("Resources/Title/Title.obj", device);
    if (titleRimModel_) {
        titleRimModel_->SetColor({ 0.24f, 0.22f, 0.20f, 1.0f });
        titleRimModel_->SetLightingEnabled(true);
        titleRimModel_->SetEnvironmentCoefficient(0.15f);
        titleRimModel_->GetTransform().scale = { 5.36f, 5.42f, 4.50f };
        titleRimModel_->GetTransform().rotate = { 0.0f, 0.0f, 0.0f };
        titleRimModel_->GetTransform().translate = { 0.0f, 6.4f, 20.24f };
    }

    // 3. 漆黒立体シャドウ層
    titleShadowModel_ = Model::LoadGLTF("Resources/Title/Title.obj", device);
    if (titleShadowModel_) {
        titleShadowModel_->SetColor({ 0.008f, 0.008f, 0.012f, 1.0f });
        titleShadowModel_->SetLightingEnabled(false);
        titleShadowModel_->SetEnvironmentCoefficient(0.0f);
        titleShadowModel_->GetTransform().scale = { 5.65f, 5.88f, 4.65f };
        titleShadowModel_->GetTransform().rotate = { 0.0f, 0.0f, 0.0f };
        titleShadowModel_->GetTransform().translate = { 0.14f, 6.22f, 20.58f };
    }

    // 4. 背面へ周期的に拡散するダークオーラ残像層
    for (int i = 0; i < 2; ++i) {
        titleAuraModels_[i] = Model::LoadGLTF("Resources/Title/Title.obj", device);
        if (titleAuraModels_[i]) {
            titleAuraModels_[i]->SetColor({ 0.16f, 0.02f, 0.04f, 0.18f });
            titleAuraModels_[i]->SetLightingEnabled(false);
            titleAuraModels_[i]->SetEnvironmentCoefficient(0.0f);
        }
    }

    // ── 定数バッファの作成 ──
    auto initTransformCB = [&](Microsoft::WRL::ComPtr<ID3D12Resource>& res, TransformationMatrix*& ptr) {
        res = CreateBufferResource(device, sizeof(TransformationMatrix));
        res->Map(0, nullptr, reinterpret_cast<void**>(&ptr));
        ptr->WVP = MakeIdentity4x4();
        ptr->World = MakeIdentity4x4();
        ptr->color = { 1.0f, 1.0f, 1.0f, 1.0f };
    };

    initTransformCB(transformResource_, transformData_);
    initTransformCB(rimTransformResource_, rimTransformData_);
    initTransformCB(shadowTransformResource_, shadowTransformData_);
    for (int i = 0; i < 2; ++i) {
        initTransformCB(auraTransformResources_[i], auraTransformData_[i]);
    }

    directionalLightResource_ = CreateBufferResource(device, sizeof(DirectionalLight));
    directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));
    directionalLightData_->color = { 0.62f, 0.65f, 0.78f, 1.0f };
    directionalLightData_->direction = Normalize({ -0.22f, -0.65f, 0.72f });
    directionalLightData_->intensity = 0.55f; // 暗く落ち着いた月光トーン

    // 文字表面を左から右へしっとりと走査する冷たい銀白色スポットライト光沢
    directionalLightData_->enableSpotLight = 1;
    directionalLightData_->spotLightPos = { 0.0f, 6.4f, 8.0f };
    directionalLightData_->spotLightDir = { 0.0f, 0.0f, 1.0f };
    directionalLightData_->spotLightRange = 38.0f;
    directionalLightData_->spotLightCosAngle = std::cos(20.0f * static_cast<float>(M_PI) / 180.0f);
    directionalLightData_->spotLightColor = { 0.52f, 0.56f, 0.68f };
    directionalLightData_->spotLightIntensity = 1.15f;
    directionalLightData_->enableNightEmissive = 0;
    directionalLightData_->numStreetLamps = 0;

    cameraResource_ = CreateBufferResource(device, sizeof(CameraDataCB));
    cameraResource_->Map(0, nullptr, reinterpret_cast<void**>(&cameraDataCB_));
    cameraDataCB_->worldPosition = camera_->GetTransform().translate;

    // ── 2DコンパクトHUDフレーム＆サイバー演出スプライト群の生成 ──
    for (int i = 0; i < 2; ++i) {
        letterboxSprites_[i]     = Sprite::Create("Title/white1x1.png", { 0.0f, 0.0f });
        letterboxEdgeSprites_[i] = Sprite::Create("Title/white1x1.png", { 0.0f, 0.0f });
        backdropGlowSprites_[i]  = Sprite::Create("circle2.png", { 0.0f, 0.0f });
    }
    visorBandSprite_      = Sprite::Create("circle2.png", { 0.0f, 0.0f });
    visorInnerBandSprite_ = Sprite::Create("Title/white1x1.png", { 0.0f, 0.0f });
    for (int i = 0; i < 4; ++i) {
        visorRailSprites_[i] = Sprite::Create("Title/white1x1.png", { 0.0f, 0.0f });
        diamondSprites_[i]   = Sprite::Create("Title/white1x1.png", { 0.0f, 0.0f });
    }
    for (int i = 0; i < 6; ++i) {
        streakSprites_[i] = Sprite::Create("Title/white1x1.png", { 0.0f, 0.0f });
    }
    for (int i = 0; i < 12; ++i) {
        emberSprites_[i] = Sprite::Create("circle2.png", { 0.0f, 0.0f });
    }
    impactFlashSprite_ = Sprite::Create("Title/white1x1.png", { 0.0f, 0.0f });
    spiderEmblemSprite_ = Sprite::Create("Title/spider_emblem.png", { 0.0f, 0.0f });
    titleLogoSprite_ = Sprite::Create("Title/title_logo.png", { 0.0f, 0.0f });
    pushSpaceSprite_ = Sprite::Create("Title/push_space.png", { 0.0f, 0.0f });
    pushRtSprite_ = Sprite::Create("Title/push_rt.png", { 0.0f, 0.0f });
    padRtIconSprite_ = Sprite::Create("ui/pad_rt.png", { 0.0f, 0.0f });
    padRtRippleSprite_ = Sprite::Create("circle2.png", { 0.0f, 0.0f });
}

void TitleScene::Finalize() {
}

void TitleScene::Update() {
    const float kDeltaTime = 1.0f / 60.0f;
    titleAnimTimer_ += kDeltaTime;

    // 背景用ゲームプレイシーンの更新
    if (gameplayScene_) {
        gameplayScene_->Update();
    }

    camera_->Update();
    Matrix4x4 viewMatrix = camera_->GetViewMatrix();
    Matrix4x4 projectionMatrix = camera_->GetProjectionMatrix();
    Matrix4x4 viewProj = Multiply(viewMatrix, projectionMatrix);

    // ── 1. タイトルロゴのモーション計算（画面上部に配置し、中央〜下部の自機を広く見せる） ──
    const Vector3 baseScale = { 5.2f, 5.2f, 4.4f };
    const Vector3 basePos   = { 0.0f, 6.4f, 20.0f };

    float introScaleX = 1.0f;
    float introScaleY = 1.0f;
    float introRotX   = 0.0f;
    float introRotY   = 0.0f;
    float introRotZ   = 0.0f;
    float introOffsetZ = 0.0f;

    if (titleAnimTimer_ < 0.42f) {
        // フェーズA (0.0s〜0.42s): 手前から回転しながら超高速ズームイン突入
        float u = titleAnimTimer_ / 0.42f;
        float easeOut = 1.0f - std::pow(1.0f - u, 4.0f);
        introScaleX  = std::lerp(2.15f, 1.0f, easeOut);
        introScaleY  = std::lerp(0.55f, 1.0f, easeOut);
        introRotX    = (1.0f - easeOut) * 0.35f;
        introRotY    = (1.0f - easeOut) * -0.52f;
        introRotZ    = (1.0f - easeOut) * -0.10f;
        introOffsetZ = (1.0f - easeOut) * -8.0f;
    } else if (titleAnimTimer_ < 0.72f) {
        // フェーズB (0.42s〜0.72s): 着弾インパクトの弾性バウンス
        float bu = 1.0f - (titleAnimTimer_ - 0.42f) / 0.30f;
        float bounce = 0.22f * bu * bu * std::cos((1.0f - bu) * 5.0f);
        introScaleX = 1.0f + bounce;
        introScaleY = 1.0f + bounce;
    }

    // 常時モーション：滑らかな8の字浮遊＆3D立体パースペクティブ揺動（ベベルと金属反射を美しく見せる）
    float floatX   = std::cos(titleAnimTimer_ * 1.15f) * 0.14f;
    float floatY   = std::sin(titleAnimTimer_ * 2.10f) * 0.24f;
    float swayRotX = std::sin(titleAnimTimer_ * 1.65f) * 0.085f;
    float swayRotY = std::sin(titleAnimTimer_ * 1.10f) * 0.135f;
    float swayRotZ = std::cos(titleAnimTimer_ * 1.40f) * 0.022f;

    // 周期的なハートビート（鼓動）パルス (1.8秒周期でドクンと力強く脈動)
    float beatCycle = std::fmod((std::max)(0.0f, titleAnimTimer_ - 0.72f), 1.8f);
    float beatPulse = 0.0f;
    if (titleAnimTimer_ >= 0.72f && beatCycle < 0.36f) {
        float bp = beatCycle / 0.36f;
        beatPulse = std::sin(bp * static_cast<float>(M_PI)) * (1.0f - bp * 0.4f);
    }

    Vector3 currentPos = {
        basePos.x + floatX,
        basePos.y + floatY,
        basePos.z + introOffsetZ
    };
    Vector3 currentRotate = {
        introRotX + swayRotX,
        introRotY + swayRotY,
        introRotZ + swayRotZ
    };
    Vector3 currentScale = {
        baseScale.x * introScaleX * (1.0f + beatPulse * 0.065f),
        baseScale.y * introScaleY * (1.0f + beatPulse * 0.065f),
        baseScale.z * (1.0f + beatPulse * 0.04f)
    };

    // ── 2. スポットライトによるリアルタイム光沢走査（文字表面を左→右へ走る冷たい銀白色の輝き） ──
    if (directionalLightData_) {
        float sweepCycle = std::fmod(titleAnimTimer_ * 0.55f, 1.0f);
        float sweepX = std::lerp(-20.0f, 20.0f, sweepCycle);
        directionalLightData_->spotLightPos = { sweepX, currentPos.y + 1.0f, currentPos.z - 11.0f };
        directionalLightData_->spotLightDir = Normalize({ -sweepX * 0.18f, -0.1f, 1.0f });
        directionalLightData_->spotLightIntensity = 1.15f + beatPulse * 0.65f;
    }

    // ── 3. 各3Dモデルレイヤーのトランスフォーム・カラー更新 ──
    // (1) メイン前面3D文字（暗く重厚な黒鉄〜暗黒血紅色）
    if (titleModel_ && transformData_) {
        titleModel_->GetTransform().scale     = currentScale;
        titleModel_->GetTransform().rotate    = currentRotate;
        titleModel_->GetTransform().translate = currentPos;
        titleModel_->SetColor({
            0.14f + 0.05f * beatPulse,
            0.025f + 0.015f * beatPulse,
            0.035f + 0.015f * beatPulse,
            1.0f
        });

        Matrix4x4 worldMatrix = MakeAffineMatrix(titleModel_->GetTransform().scale, titleModel_->GetTransform().rotate, titleModel_->GetTransform().translate);
        transformData_->World = worldMatrix;
        transformData_->WVP   = Multiply(worldMatrix, viewProj);
    }

    // (2) 燻し銀・ダークブロンズのリム縁取り層
    if (titleRimModel_ && rimTransformData_) {
        titleRimModel_->GetTransform().scale = {
            currentScale.x * 1.030f,
            currentScale.y * 1.045f,
            currentScale.z * 1.020f
        };
        titleRimModel_->GetTransform().rotate = currentRotate;
        titleRimModel_->GetTransform().translate = {
            currentPos.x,
            currentPos.y,
            currentPos.z + 0.24f
        };
        titleRimModel_->SetColor({
            0.24f + 0.06f * beatPulse,
            0.22f + 0.05f * beatPulse,
            0.20f + 0.05f * beatPulse,
            1.0f
        });

        Matrix4x4 rimWorld = MakeAffineMatrix(titleRimModel_->GetTransform().scale, titleRimModel_->GetTransform().rotate, titleRimModel_->GetTransform().translate);
        rimTransformData_->World = rimWorld;
        rimTransformData_->WVP   = Multiply(rimWorld, viewProj);
    }

    // (3) 漆黒＆ダーククリムゾン立体シャドウ層（文字単体で背景からくっきり分離させる太縁取り）
    if (titleShadowModel_ && shadowTransformData_) {
        titleShadowModel_->GetTransform().scale = {
            currentScale.x * 1.085f,
            currentScale.y * 1.135f,
            currentScale.z * 1.055f
        };
        titleShadowModel_->GetTransform().rotate = currentRotate;
        titleShadowModel_->GetTransform().translate = {
            currentPos.x + 0.15f,
            currentPos.y - 0.18f,
            currentPos.z + 0.58f
        };

        Matrix4x4 shadowWorld = MakeAffineMatrix(titleShadowModel_->GetTransform().scale, titleShadowModel_->GetTransform().rotate, titleShadowModel_->GetTransform().translate);
        shadowTransformData_->World = shadowWorld;
        shadowTransformData_->WVP   = Multiply(shadowWorld, viewProj);
    }

    // (4) 背面へ周期的に拡大・拡散する2重の3Dダークオーラ残像層
    for (int i = 0; i < 2; ++i) {
        if (titleAuraModels_[i] && auraTransformData_[i]) {
            float auraPhase = std::fmod(titleAnimTimer_ * 1.25f + i * 0.5f, 1.0f);
            float expand = 1.05f + 0.34f * auraPhase;
            float alpha  = (1.0f - auraPhase) * (1.0f - auraPhase) * (0.28f + 0.12f * beatPulse);

            titleAuraModels_[i]->GetTransform().scale = {
                currentScale.x * expand,
                currentScale.y * (1.05f + 0.42f * auraPhase),
                currentScale.z
            };
            titleAuraModels_[i]->GetTransform().rotate = currentRotate;
            titleAuraModels_[i]->GetTransform().translate = {
                currentPos.x,
                currentPos.y,
                currentPos.z + 0.95f + i * 0.35f
            };

            // レイヤー別のオーラ色テーブル（0: 暗黒深紅, 1: 暗灰銀）
            static constexpr Vector4 kAuraLayerBaseColors[2] = {
                { 0.16f, 0.02f, 0.03f, 0.55f },
                { 0.18f, 0.18f, 0.22f, 0.40f },
            };
            const Vector4& baseAura = kAuraLayerBaseColors[i];
            titleAuraModels_[i]->SetColor({ baseAura.x, baseAura.y, baseAura.z, alpha * baseAura.w });

            Matrix4x4 auraWorld = MakeAffineMatrix(titleAuraModels_[i]->GetTransform().scale, titleAuraModels_[i]->GetTransform().rotate, titleAuraModels_[i]->GetTransform().translate);
            auraTransformData_[i]->World = auraWorld;
            auraTransformData_[i]->WVP   = Multiply(auraWorld, viewProj);
            auraTransformData_[i]->color = { 1.0f, 1.0f, 1.0f, 1.0f };
        }
    }

    cameraDataCB_->worldPosition = camera_->GetTransform().translate;

    if (inputDelay_ > 0) {
        inputDelay_--;
    } else if (!isTransitioningToGame_) {
        // SPACEキーまたはENTERキーまたはRT押下でブースト加速＆斜め斬撃画面遷移を開始
        if (input_->IsKeyTriggered(DIK_SPACE) || input_->IsKeyTriggered(DIK_RETURN) || input_->IsRightTriggerTriggered()) {
            isTransitioningToGame_ = true;
            transitionTimer_ = 0.0f;
            if (gameplayScene_) {
                gameplayScene_->TriggerTitleTransitionBoost();
            }
            // 斜め斬撃＆上下分割による画面遷移を即座に開始
            SceneManager::GetInstance()->ChangeScene("GAMEPLAY");
        }
    }
}

void TitleScene::Draw() {
    // 1. 背景ゲームシーンの描画（画面中央〜下部に自機がダイナミックに映る）
    if (gameplayScene_) {
        gameplayScene_->Draw();
    }

    ID3D12GraphicsCommandList* commandList = DirectXCommon::GetInstance()->GetCommandList();
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = DirectXCommon::GetInstance()->GetDsvHandle();

    // 2. 深度バッファのみをクリア（背景画像の上にタイトル演出と3Dモデルを重ねるため）
    DirectXCommon::GetInstance()->TransitionDepthStencilState(D3D12_RESOURCE_STATE_DEPTH_WRITE);
    commandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    // デスクリプタヒープのセット
    ID3D12DescriptorHeap* modelHeaps[] = { TextureManager::GetInstance()->GetSrvHeap() };
    commandList->SetDescriptorHeaps(1, modelHeaps);

    const float clientW = static_cast<float>(WinApp::kClientWidth);
    const float clientH = static_cast<float>(WinApp::kClientHeight);
    const float halfClientW = clientW * 0.5f;
    const float halfClientH = clientH * 0.5f;
    Matrix4x4 projectionSprite = MakeOrthographicMatrix(-halfClientW, halfClientH, halfClientW, -halfClientH, 0.0f, 100.0f);
    Matrix4x4 viewProjSprite = Multiply(MakeIdentity4x4(), projectionSprite);

    // 中心基準＆任意のZ回転でスプライトを描画する共通ヘルパー呼び出し
    auto drawCenteredSprite = [&](Sprite* spr, float cx, float cy, float w, float h, float rotZ, const Vector4& col) {
        if (spr) {
            spr->DrawCentered(commandList, viewProjSprite, cx, cy, w, h, rotZ, col);
        }
    };

    float t = titleAnimTimer_;
    float barOpen = std::clamp(t / 0.32f, 0.0f, 1.0f);
    barOpen = 1.0f - (1.0f - barOpen) * (1.0f - barOpen);

    float beatCycle = std::fmod((std::max)(0.0f, t - 0.72f), 1.8f);
    float beatPulse = 0.0f;
    if (t >= 0.72f && beatCycle < 0.36f) {
        float bp = beatCycle / 0.36f;
        beatPulse = std::sin(bp * static_cast<float>(M_PI)) * (1.0f - bp * 0.4f);
    }

    // 3Dタイトルモデルの中心座標に対応する2Dスクリーン座標 (Y=6.4, Z=20, CameraZ=-40)
    constexpr float kWorldToScreenScale = 26.216f;
    constexpr float kDefaultTitleWorldY = 6.4f;
    float titleScreenX = (titleModel_ ? titleModel_->GetTransform().translate.x : 0.0f) * kWorldToScreenScale;
    float titleScreenY = (titleModel_ ? titleModel_->GetTransform().translate.y : kDefaultTitleWorldY) * kWorldToScreenScale;
    const float visorTilt = -0.018f; // 約 -1.0度のシャープな傾斜

    // ── 3. 一体型タイトルロゴ「巣喰う街」＆蜘蛛紋章＆「PUSH TO SPACE」の描画 ──
    if (graphicsPipeline_ && graphicsPipeline_->GetSpriteRootSignature() && graphicsPipeline_->GetSpritePipelineState()) {
        commandList->SetGraphicsRootSignature(graphicsPipeline_->GetSpriteRootSignature());
        commandList->SetPipelineState(graphicsPipeline_->GetSpritePipelineState());

        // (1) 文字の直後だけを暗く引き締める局所ダークシャドウ（拡大したロゴ・紋章に合わせて調整）
        drawCenteredSprite(visorBandSprite_.get(), titleScreenX, titleScreenY, 940.0f * barOpen, 280.0f * barOpen, 0.0f, { 0.002f, 0.002f, 0.006f, 0.78f * barOpen });

        // (2) モンスターハンター風のタイトル右側・背面 蜘蛛紋章イラスト（文字と比例させて拡大）
        if (spiderEmblemSprite_) {
            const float emblemH = 325.0f * (0.94f + 0.06f * barOpen);
            const float emblemW = emblemH * (577.0f / 444.0f);
            const float emblemX = titleScreenX + 275.0f;
            const float emblemY = titleScreenY - 4.0f;
            const float emblemAlpha = (0.65f + 0.06f * beatPulse) * barOpen;
            drawCenteredSprite(spiderEmblemSprite_.get(), emblemX, emblemY, emblemW, emblemH, 0.0f, { 0.85f, 0.82f, 0.80f, emblemAlpha });
        }

        // (3) 完全一体型 蜘蛛の巣タイトルロゴ「巣喰う街」（蜘蛛紋章と比例させて拡大）
        if (titleLogoSprite_) {
            float floatY = std::sin(t * 1.45f) * 3.0f;
            const float logoW = 840.0f * (0.97f + 0.03f * barOpen + 0.012f * beatPulse);
            const float logoH = logoW * (460.0f / 1600.0f);
            drawCenteredSprite(titleLogoSprite_.get(), titleScreenX, titleScreenY + floatY, logoW, logoH, 0.0f, { 1.0f, 1.0f, 1.0f, barOpen });
        }

        // (4) 画面下部の「PUSH TO SPACE / 動くRTボタン」案内
        const bool isPadConnected = (input_ && input_->IsControllerConnected());
        if (barOpen > 0.3f) {
            const float pushY = -halfClientH + 74.0f;
            if (isPadConnected && pushRtSprite_ && padRtIconSprite_) {
                float pulseAlpha = (0.72f + 0.28f * std::sin(t * 2.6f)) * barOpen;
                const float bannerW = 540.0f;
                const float bannerH = bannerW * (84.0f / 720.0f);
                drawCenteredSprite(pushRtSprite_.get(), 0.0f, pushY, bannerW, bannerH, 0.0f, { 1.0f, 1.0f, 1.0f, pulseAlpha });

                // 共通UIヘルパーによる押し込み＆波紋アニメーション付きRTボタン描画
                Sprite::DrawAnimatedRtPrompt(
                    commandList, viewProjSprite,
                    padRtIconSprite_.get(), padRtRippleSprite_.get(),
                    0.0f, pushY, t, barOpen,
                    input_->GetRightTrigger(), input_->IsRightTriggerPressed());
            } else if (pushSpaceSprite_) {
                float pulseAlpha = (0.55f + 0.45f * std::sin(t * 2.6f)) * barOpen;
                const float pushW = 460.0f;
                const float pushH = pushW * (84.0f / 720.0f);
                drawCenteredSprite(pushSpaceSprite_.get(), 0.0f, pushY, pushW, pushH, 0.0f, { 1.0f, 1.0f, 1.0f, pulseAlpha });
            }
        }
    }
}
