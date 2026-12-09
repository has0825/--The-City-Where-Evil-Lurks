#include "GameOverScene.h"
#include "SceneManager.h"
#include "WinApp.h"
#include "TextureManager.h"
#include "SrvManager.h"
#include "MathUtil.h"
#include "DirectXCommon.h"
#include <algorithm>
#include <numbers>

using namespace myEngine;

namespace {
constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kDegToRad = kPi / 180.0f;
constexpr float kFixedDeltaTime = 1.0f / 60.0f;
}

void GameOverScene::Initialize() {
    // 前のシーンのリソースを即座に解放
    SceneManager::GetInstance()->ClearPreviousScene();

    input_ = Input::GetInstance();
    graphicsPipeline_ = GraphicsPipeline::GetInstance();
    DirectXCommon* dxCommon = DirectXCommon::GetInstance();
    ID3D12Device* device = dxCommon->GetDevice();

    // クリアカラーを黒に設定
    dxCommon->SetClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    // 砂嵐明け演出用ポストプロセス＆定数バッファの初期化
    postProcess_ = std::make_unique<PostProcess>();
    postProcess_->Initialize(dxCommon, WinApp::kClientWidth, WinApp::kClientHeight);
    randomParamResource_ = CreateBufferResource(device, sizeof(RandomParameter));
    randomParamResource_->Map(0, nullptr, reinterpret_cast<void**>(&randomParamData_));
    randomParamData_->time = 0.0f;
    randomParamData_->noiseScale = 420.0f;
    randomParamData_->noiseStrength = 1.0f;
    randomParamData_->isColorNoise = 0.0f;
    randomParamData_->isMultiplyNoise = 0.0f;
    staticClearTimer_ = 0.0f;
    staticNoiseTime_ = 0.0f;

    camera_ = std::make_unique<Camera>(WinApp::kClientWidth, WinApp::kClientHeight);
    camera_->SetTranslate({ 0.0f, 0.0f, -40.0f });

    // テクスチャロード
    TextureManager::GetInstance()->LoadTexture("Player2/Player_basecolor.JPEG");
    TextureManager::GetInstance()->LoadTexture("douro.jpg");
    TextureManager::GetInstance()->LoadTexture("test.dds"); // 環境マップ用
    TextureManager::GetInstance()->LoadTexture("white1x1.png");

    // プレイヤー・床モデルの読み込み
    playerModel_ = Model::LoadGLTF("Resources/Player2/Player.obj", device);
    if (playerModel_) {
        playerModel_->GetTransform().scale = { 6.0f, 6.0f, 6.0f };
        // 逆さま（ひっくり返って）地面に墜落している演出
        playerModel_->GetTransform().rotate = { 0.2f, 0.5f, kPi + 0.3f };
        playerModel_->GetTransform().translate = { 0.0f, -3.8f, 28.0f }; // 少し上に上げて床とのめり込みを防止 (Z=28)
        playerModel_->SetEnvironmentCoefficient(0.0f); // 環境反射を無効にしてライトの影を際立たせる
    }

    // 床モデル作成 (上面平面、法線を真上に設定してスポットライトを綺麗に受ける)
    ModelData floorModelData;
    floorModelData.vertices = {
        { {-30.0f, 0.0f, -30.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 1.0f, 0.0f} },
        { {-30.0f, 0.0f,  30.0f, 1.0f}, {0.0f, 0.0f}, {0.0f, 1.0f, 0.0f} },
        { { 30.0f, 0.0f, -30.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 1.0f, 0.0f} },
        { { 30.0f, 0.0f,  30.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 1.0f, 0.0f} },
    };
    floorModelData.indices = {
        0, 1, 2,
        2, 1, 3
    };
    floorModel_ = std::make_unique<Model>();
    floorModel_->Initialize(floorModelData, device);
    floorModel_->GetTransform().scale = { 1.0f, 1.0f, 1.0f };
    floorModel_->GetTransform().translate = { 0.0f, -5.0f, 28.0f }; // プレイヤーの足元 (Z=28)
    floorModel_->SetEnvironmentCoefficient(0.0f);

    // 定数バッファの作成（共通ラムダで生成・初期化を共通化）
    auto createTransformCB = [&](Microsoft::WRL::ComPtr<ID3D12Resource>& res, TransformationMatrix*& mappedData) {
        res = CreateBufferResource(device, sizeof(TransformationMatrix));
        res->Map(0, nullptr, reinterpret_cast<void**>(&mappedData));
        mappedData->WVP = MakeIdentity4x4();
        mappedData->World = MakeIdentity4x4();
        mappedData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
    };
    createTransformCB(playerTransformResource_, playerTransformData_);
    createTransformCB(floorTransformResource_, floorTransformData_);

    directionalLightResource_ = CreateBufferResource(device, sizeof(DirectionalLight));
    directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));
    // 文字を非常にかすかに見せるための極小の平行光源
    directionalLightData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
    directionalLightData_->direction = Normalize({ 0.0f, -1.0f, 1.0f });
    directionalLightData_->intensity = 0.05f;

    // スポットライトの設定（プレイヤーの少し上から真下に照射）
    directionalLightData_->enableSpotLight = 1;
    directionalLightData_->spotLightPos = { 0.0f, 6.0f, 28.0f }; // プレイヤーの上部 (Z=28)
    directionalLightData_->spotLightRange = 25.0f;
    directionalLightData_->spotLightDir = { 0.0f, -1.0f, 0.0f }; // 真下に向けて照射
    directionalLightData_->spotLightCosAngle = std::cos(15.0f * kDegToRad); // コーン角度を15度に狭め、円形を明瞭にする
    directionalLightData_->spotLightColor = { 1.0f, 1.0f, 1.0f };
    directionalLightData_->spotLightIntensity = 8.0f; // 強度を上げてスポットライトを強調
    directionalLightData_->enableNightEmissive = 0;
    directionalLightData_->numStreetLamps = 0;

    cameraResource_ = CreateBufferResource(device, sizeof(CameraDataCB));
    cameraResource_->Map(0, nullptr, reinterpret_cast<void**>(&cameraDataCB_));
    cameraDataCB_->worldPosition = camera_->GetTransform().translate;

    // 統一2D UIテクスチャのロードとスプライト初期化
    TextureManager::GetInstance()->LoadTexture("gameover_logo.png");
    TextureManager::GetInstance()->LoadTexture("gameover_restart.png");
    TextureManager::GetInstance()->LoadTexture("gameover_title.png");
    TextureManager::GetInstance()->LoadTexture("gameover_push_space.png");
    TextureManager::GetInstance()->LoadTexture("gameover_push_rt.png");
    TextureManager::GetInstance()->LoadTexture("human/white.png");

    gameOverLogoSprite_ = Sprite::Create("gameover_logo.png", { 0.0f, 0.0f });
    restartSprite_ = Sprite::Create("gameover_restart.png", { 0.0f, 0.0f });
    titleSprite_ = Sprite::Create("gameover_title.png", { 0.0f, 0.0f });
    pushSpaceSprite_ = Sprite::Create("gameover_push_space.png", { 0.0f, 0.0f });
    pushRtSprite_ = Sprite::Create("gameover_push_rt.png", { 0.0f, 0.0f });
    padRtIconSprite_ = Sprite::Create("ui/pad_rt.png", { 0.0f, 0.0f });
    padRtRippleSprite_ = Sprite::Create("circle2.png", { 0.0f, 0.0f });
    for (int k = 0; k < 4; ++k) {
        selectArrowSprites_[k] = Sprite::Create("human/white.png", { 0.0f, 0.0f });
    }
    // 白フラッシュ用スプライトの初期化
    whiteFlashSprite_ = Sprite::Create("white1x1.png", { 0.0f, 0.0f });
    if (whiteFlashSprite_) {
        whiteFlashSprite_->GetTransform().scale = { (float)WinApp::kClientWidth, (float)WinApp::kClientHeight, 1.0f };
        whiteFlashSprite_->GetTransform().translate = { -(float)WinApp::kClientWidth / 2.0f, -(float)WinApp::kClientHeight / 2.0f, 0.0f };
        whiteFlashSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f }); // 初期値は完全に透明
    }
}

void GameOverScene::Finalize() {
}

void GameOverScene::Update() {
    const float kDeltaTime = kFixedDeltaTime;
    DirectXCommon* dxCommon = DirectXCommon::GetInstance();

    animTimer_ += kDeltaTime;

    if (transitionPhase_ == TransitionPhase::kNone) {
        // 左右キー・A/Dキー・左スティック・十字キーで選択の切り替え（左：再開 RESTART、右：タイトルへ TITLE）
        if (input_->IsKeyTriggered(DIK_LEFT) || input_->IsKeyTriggered(DIK_A) ||
            input_->IsLeftStickLeftTriggered() || input_->IsPadButtonTriggered(XINPUT_GAMEPAD_DPAD_LEFT)) {
            selection_ = Selection::kRestart;
        }
        if (input_->IsKeyTriggered(DIK_RIGHT) || input_->IsKeyTriggered(DIK_D) ||
            input_->IsLeftStickRightTriggered() || input_->IsPadButtonTriggered(XINPUT_GAMEPAD_DPAD_RIGHT)) {
            selection_ = Selection::kTitlehe;
        }
        if (input_->IsKeyTriggered(DIK_UP) || input_->IsKeyTriggered(DIK_W) ||
            input_->IsKeyTriggered(DIK_DOWN) || input_->IsKeyTriggered(DIK_S) ||
            input_->IsLeftStickUpTriggered() || input_->IsLeftStickDownTriggered() ||
            input_->IsPadButtonTriggered(XINPUT_GAMEPAD_DPAD_UP) || input_->IsPadButtonTriggered(XINPUT_GAMEPAD_DPAD_DOWN)) {
            selection_ = (selection_ == Selection::kRestart) ? Selection::kTitlehe : Selection::kRestart;
        }

        // ライトパラメータを初期状態に維持
        directionalLightData_->spotLightPos = { 0.0f, 6.0f, 28.0f };
        directionalLightData_->spotLightDir = { 0.0f, -1.0f, 0.0f };
        directionalLightData_->spotLightCosAngle = std::cos(15.0f * kDegToRad);
        directionalLightData_->spotLightIntensity = 8.0f;
        directionalLightData_->intensity = 0.05f;
        dxCommon->SetClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        if (whiteFlashSprite_) {
            whiteFlashSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
        }

        // スペースまたはエンターまたはRTで決定（砂嵐が晴れる直後の誤操作を防ぐため0.5秒経過後から受付）
        if (staticClearTimer_ >= 0.5f && (input_->IsKeyTriggered(DIK_SPACE) || input_->IsKeyTriggered(DIK_RETURN) || input_->IsRightTriggerTriggered())) {
            if (selection_ == Selection::kRestart) {
                transitionPhase_ = TransitionPhase::kToRestart;
                transitionTimer_ = 0.0f;
            } else {
                transitionPhase_ = TransitionPhase::kToTitle;
                transitionTimer_ = 0.0f;
            }
        }
    } else {
        // 遷移演出の更新
        transitionTimer_ += kDeltaTime;
        float t = (std::min)(transitionTimer_ / kTransitionTime, 1.0f);

        if (transitionPhase_ == TransitionPhase::kToTitle) {
            // スポットライトが徐々にライトを狭めて消してタイトル画面に行く演出
            // コーン角度を 15度 -> 0度へ
            float angle = 15.0f * (1.0f - t);
            directionalLightData_->spotLightCosAngle = std::cos(angle * kDegToRad);
            // スポットライト強度を 8.0f -> 0.0fへ
            directionalLightData_->spotLightIntensity = 8.0f * (1.0f - t);
            // 極小の平行光源の強度も0へ
            directionalLightData_->intensity = 0.05f * (1.0f - t);

            if (t >= 1.0f) {
                SceneManager::GetInstance()->ChangeScene("TITLE");
            }
        } else if (transitionPhase_ == TransitionPhase::kToRestart) {
            // 全体の1.0秒のうち、前半0.5秒でスポットライトがカメラの正面に移動しつつ、カメラのほうを向く
            if (t <= 0.5f) {
                float t2 = t / 0.5f;
                Vector3 startPos = { 0.0f, 6.0f, 28.0f };
                Vector3 endPos = { 0.0f, 0.0f, -30.0f }; // カメラの手前10の距離
                directionalLightData_->spotLightPos = {
                    startPos.x + (endPos.x - startPos.x) * t2,
                    startPos.y + (endPos.y - startPos.y) * t2,
                    startPos.z + (endPos.z - startPos.z) * t2
                };

                Vector3 cameraPos = camera_->GetTransform().translate;
                Vector3 spotLightPos = directionalLightData_->spotLightPos;
                Vector3 targetDir = { cameraPos.x - spotLightPos.x, cameraPos.y - spotLightPos.y, cameraPos.z - spotLightPos.z };
                
                float len = std::sqrt(targetDir.x * targetDir.x + targetDir.y * targetDir.y + targetDir.z * targetDir.z);
                if (len > 0.0f) {
                    targetDir.x /= len;
                    targetDir.y /= len;
                    targetDir.z /= len;
                } else {
                    targetDir = { 0.0f, 0.0f, -1.0f };
                }

                Vector3 startDir = { 0.0f, -1.0f, 0.0f }; // 真下
                Vector3 currentDir = {
                    startDir.x + (targetDir.x - startDir.x) * t2,
                    startDir.y + (targetDir.y - startDir.y) * t2,
                    startDir.z + (targetDir.z - startDir.z) * t2
                };
                directionalLightData_->spotLightDir = Normalize(currentDir);

                // コーン角度を広げる 15度 -> 180度
                float angle = 15.0f + 165.0f * t2;
                directionalLightData_->spotLightCosAngle = std::cos(angle * kDegToRad);

                // 強度を急増させる 8.0f -> 300.0f
                directionalLightData_->spotLightIntensity = 8.0f + 292.0f * t2;

                // 画面クリアカラーは黒のまま、フェード板は透明
                dxCommon->SetClearColor(0.0f, 0.0f, 0.0f, 1.0f);
                if (whiteFlashSprite_) {
                    whiteFlashSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
                }
            } else {
                // 後半：スポットライトがカメラの正面に到達。そこから0.2秒で画面全体を徐々に真っ白にする
                float t3 = (std::min)((t - 0.5f) / 0.2f, 1.0f);

                // パラメータを最大状態に維持
                directionalLightData_->spotLightPos = { 0.0f, 0.0f, -30.0f };
                directionalLightData_->spotLightDir = { 0.0f, 0.0f, -1.0f };
                directionalLightData_->spotLightCosAngle = std::cos(180.0f * kDegToRad);
                directionalLightData_->spotLightIntensity = 300.0f;

                // フェード板の不透明度を徐々に上げて画面全体を真っ白にする
                if (whiteFlashSprite_) {
                    whiteFlashSprite_->SetColor({ 1.0f, 1.0f, 1.0f, t3 });
                }
            }

            // 完全に真っ白（t3が1.0に達するt=0.7）になったら即座にゲームスタート（シーン遷移）
            if (t >= 0.7f) {
                SceneManager::GetInstance()->ChangeScene("GAMEPLAY");
            }
        }
    }

    // プレイヤー・床モデルの行列更新（共通ヘルパー関数）
    const Matrix4x4 viewProjMatrix = Multiply(camera_->GetViewMatrix(), camera_->GetProjectionMatrix());
    auto updateModelTransform = [&](Model* model, TransformationMatrix* mappedData) {
        if (model && mappedData) {
            Matrix4x4 world = MakeAffineMatrix(model->GetTransform().scale, model->GetTransform().rotate, model->GetTransform().translate);
            mappedData->World = world;
            mappedData->WVP = Multiply(world, viewProjMatrix);
        }
    };
    updateModelTransform(playerModel_.get(), playerTransformData_);
    updateModelTransform(floorModel_.get(), floorTransformData_);

    // 白フラッシュスプライトの更新
    if (whiteFlashSprite_) {
        whiteFlashSprite_->Update();
    }

    // テレビ砂嵐明けタイマー＆ノイズパラメータ更新 (1.0 → 0.0 へ徐々に明ける)
    if (staticClearTimer_ < kStaticClearDuration) {
        staticClearTimer_ += kFixedDeltaTime;
        staticNoiseTime_ += kFixedDeltaTime * 2.5f;
        float t = std::clamp(staticClearTimer_ / kStaticClearDuration, 0.0f, 1.0f);
        float strength = (1.0f - t) * (1.0f - t); // 最初は濃い砂嵐から徐々にクリアに晴れる
        if (randomParamData_) {
            randomParamData_->time = staticNoiseTime_;
            randomParamData_->noiseScale = 420.0f;
            randomParamData_->noiseStrength = strength;
            randomParamData_->isColorNoise = 0.0f;
            randomParamData_->isMultiplyNoise = 0.0f;
        }
    }

    cameraDataCB_->worldPosition = camera_->GetTransform().translate;
}

void GameOverScene::Draw() {
    ID3D12GraphicsCommandList* commandList = DirectXCommon::GetInstance()->GetCommandList();

    bool useStaticPostProcess = (staticClearTimer_ < kStaticClearDuration) && postProcess_ && graphicsPipeline_ &&
                                graphicsPipeline_->GetRandomPipelineState() && graphicsPipeline_->GetFullscreenRootSignature();
    if (useStaticPostProcess) {
        postProcess_->PreDraw();
    }

    // デスクリプタヒープのセット
    ID3D12DescriptorHeap* modelHeaps[] = { TextureManager::GetInstance()->GetSrvHeap() };
    commandList->SetDescriptorHeaps(1, modelHeaps);

    if (graphicsPipeline_ && graphicsPipeline_->GetObject3dPipelineState() && graphicsPipeline_->GetObject3dRootSignature()) {
        commandList->SetPipelineState(graphicsPipeline_->GetObject3dPipelineState());
        commandList->SetGraphicsRootSignature(graphicsPipeline_->GetObject3dRootSignature());

        // ライト、カメラの定数バッファをセット
        if (directionalLightResource_) commandList->SetGraphicsRootConstantBufferView(4, directionalLightResource_->GetGPUVirtualAddress());
        if (cameraResource_) commandList->SetGraphicsRootConstantBufferView(5, cameraResource_->GetGPUVirtualAddress());

        // プレイヤーモデルを描画
        if (playerTransformResource_) commandList->SetGraphicsRootConstantBufferView(1, playerTransformResource_->GetGPUVirtualAddress());
        if (playerModel_) {
            playerModel_->DrawModel(
                commandList,
                TextureManager::GetInstance()->GetSrvHandleGPU("Player2/Player_basecolor.JPEG"),
                TextureManager::GetInstance()->GetSrvHandleGPU("test.dds")
            );
        }

        // 床モデルを描画 (床にスポットライトが当たって明るい円ができる)
        if (floorTransformResource_) commandList->SetGraphicsRootConstantBufferView(1, floorTransformResource_->GetGPUVirtualAddress());
        if (floorModel_) {
            floorModel_->DrawModel(
                commandList,
                TextureManager::GetInstance()->GetSrvHandleGPU("douro.jpg"),
                TextureManager::GetInstance()->GetSrvHandleGPU("test.dds")
            );
        }

        // ── 統一2D UIスプライト（GameOverロゴ、左右選択ボタン、下部PushSpace案内）描画 ──
        if (graphicsPipeline_ && graphicsPipeline_->GetSpriteRootSignature() && graphicsPipeline_->GetSpritePipelineState()) {
            commandList->SetGraphicsRootSignature(graphicsPipeline_->GetSpriteRootSignature());
            commandList->SetPipelineState(graphicsPipeline_->GetSpritePipelineState());

            float halfClientW = WinApp::kClientWidth / 2.0f;
            float halfClientH = WinApp::kClientHeight / 2.0f;
            Matrix4x4 projectionSprite = MakeOrthographicMatrix(-halfClientW, halfClientH, halfClientW, -halfClientH, 0.0f, 100.0f);
            Matrix4x4 viewProjSprite = Multiply(MakeIdentity4x4(), projectionSprite);

            // 遷移中のフェードアウト係数
            float uiFade = 1.0f;
            if (transitionPhase_ == TransitionPhase::kToTitle) {
                uiFade = (std::max)(0.0f, 1.0f - (transitionTimer_ / kTransitionTime));
            }

            // 1. GAME OVER ロゴ（画面上部中央・ダーククリムゾン）
            if (gameOverLogoSprite_) {
                constexpr float kLogoW = 580.0f;
                constexpr float kLogoH = 140.0f;
                constexpr float kLogoPosY = 180.0f;
                float logoPulse = 1.0f + 0.015f * std::sin(animTimer_ * 3.0f);
                Vector4 logoCol = { 1.0f, 1.0f, 1.0f, 1.0f * uiFade };
                gameOverLogoSprite_->DrawCentered(commandList, viewProjSprite, 0.0f, kLogoPosY, kLogoW * logoPulse, kLogoH * logoPulse, 0.0f, logoCol);
            }

            // 2. 左右選択ボタン (RESTART / TITLE) をデータテーブル駆動で描画
            constexpr float kBaseBtnW = 360.0f;
            constexpr float kBaseBtnH = 105.0f;
            constexpr float kBtnPosY  = -30.0f;
            constexpr float kSelectedScale = 1.08f;
            constexpr float kUnselectedScale = 0.92f;
            constexpr float kDiamondSize = 16.0f;
            constexpr float kDiamondRot = kPi * 0.25f;

            /// <summary>
            /// ゲームオーバー選択ボタン1項目分の配置・描画設定構造体。
            /// </summary>
            struct MenuButtonDef {
                Selection type;
                Sprite* sprite;
                float posX;
                Vector4 cursorColor;
                int leftArrowIndex;
                int rightArrowIndex;
            };
            const MenuButtonDef kMenuButtons[] = {
                { Selection::kRestart, restartSprite_.get(), -320.0f, { 0.25f, 0.95f, 0.75f, 0.95f }, 0, 1 },
                { Selection::kTitlehe, titleSprite_.get(),    320.0f, { 1.00f, 0.85f, 0.30f, 0.95f }, 2, 3 },
            };

            const float pulse = 1.0f + 0.035f * std::sin(animTimer_ * 7.5f);
            for (const auto& btn : kMenuButtons) {
                if (!btn.sprite) continue;
                const bool isSelected = (selection_ == btn.type);
                const float scale = isSelected ? (kSelectedScale * pulse) : kUnselectedScale;
                const Vector4 col = isSelected
                    ? Vector4{ 1.0f, 1.0f, 1.0f, 1.0f * uiFade }
                    : Vector4{ 0.38f, 0.40f, 0.44f, 0.55f * uiFade };
                btn.sprite->DrawCentered(commandList, viewProjSprite, btn.posX, kBtnPosY, kBaseBtnW * scale, kBaseBtnH * scale, 0.0f, col);

                if (isSelected && uiFade > 0.01f) {
                    const float diaShift = (kBaseBtnW * scale * 0.5f) + 24.0f + 4.0f * std::sin(animTimer_ * 10.0f);
                    const Vector4 diaCol = { btn.cursorColor.x, btn.cursorColor.y, btn.cursorColor.z, btn.cursorColor.w * uiFade };
                    if (selectArrowSprites_[btn.leftArrowIndex]) {
                        selectArrowSprites_[btn.leftArrowIndex]->DrawCentered(commandList, viewProjSprite, btn.posX - diaShift, kBtnPosY, kDiamondSize, kDiamondSize, kDiamondRot, diaCol);
                    }
                    if (selectArrowSprites_[btn.rightArrowIndex]) {
                        selectArrowSprites_[btn.rightArrowIndex]->DrawCentered(commandList, viewProjSprite, btn.posX + diaShift, kBtnPosY, kDiamondSize, kDiamondSize, kDiamondRot, diaCol);
                    }
                }
            }

            // 3. PUSH [ SPACE ] / 動く [ RT ] ボタン TO SELECT（画面最下部の案内テキスト）
            const bool isPadConnected = (input_ && input_->IsControllerConnected());
            constexpr float kSpaceW = 480.0f;
            constexpr float kSpaceH = 75.0f;
            constexpr float kSpacePosY = -260.0f;
            float spaceBlink = 0.78f + 0.22f * std::sin(animTimer_ * 4.0f);

            if (isPadConnected && pushRtSprite_) {
                Vector4 spaceCol = { 0.90f, 0.94f, 0.98f, spaceBlink * uiFade };
                pushRtSprite_->DrawCentered(commandList, viewProjSprite, 0.0f, kSpacePosY, kSpaceW, kSpaceH, 0.0f, spaceCol);

                // 共通UIヘルパーによる押し込み＆波紋アニメーション付きRTボタン描画
                Sprite::DrawAnimatedRtPrompt(
                    commandList, viewProjSprite,
                    padRtIconSprite_.get(), padRtRippleSprite_.get(),
                    -56.0f, kSpacePosY + 13.0f, animTimer_, uiFade,
                    input_->GetRightTrigger(), input_->IsRightTriggerPressed(),
                    34.0f, 42.0f);
            } else if (pushSpaceSprite_) {
                Vector4 spaceCol = { 0.85f, 0.90f, 0.95f, spaceBlink * uiFade };
                pushSpaceSprite_->DrawCentered(commandList, viewProjSprite, 0.0f, kSpacePosY, kSpaceW, kSpaceH, 0.0f, spaceCol);
            }

            // 4. 白フラッシュスプライト（シーン遷移時の全画面フラッシュ）
            if (whiteFlashSprite_) {
                whiteFlashSprite_->Draw(commandList, viewProjSprite);
            }
        }
        }

    // 砂嵐明けポストプロセスの適用（オフスクリーン → バックバッファへテレビ砂嵐合成で描画）
    if (useStaticPostProcess) {
        postProcess_->PostDraw();

        // 描画先をバックバッファへ戻す（これがないとオフスクリーン終了後にバックバッファへ描かれず真っ暗になる）
        DirectXCommon* dxCommon = DirectXCommon::GetInstance();
        D3D12_CPU_DESCRIPTOR_HANDLE backBufferHandle = dxCommon->GetCurrentBackBufferRtvHandle();
        D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = dxCommon->GetDsvHandle();
        commandList->OMSetRenderTargets(1, &backBufferHandle, false, &dsvHandle);

        SrvManager::GetInstance()->PreDraw();
        commandList->SetPipelineState(graphicsPipeline_->GetRandomPipelineState());
        commandList->SetGraphicsRootSignature(graphicsPipeline_->GetFullscreenRootSignature());
        SrvManager::GetInstance()->SetGraphicsRootDescriptorTable(0, postProcess_->GetSrvIndex());
        if (randomParamResource_) {
            commandList->SetGraphicsRootConstantBufferView(1, randomParamResource_->GetGPUVirtualAddress());
        }
        commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        commandList->DrawInstanced(3, 1, 0, 0);
    }
    }
