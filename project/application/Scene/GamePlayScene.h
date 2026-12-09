#pragma once
#include "BaseScene.h"
#include "DirectXCommon.h"
#include "Input.h"
#include "Audio.h"
#include "Model.h"
#include "Camera.h"
#include "GraphicsPipeline.h"
#include "Skybox.h"
#include "DataTypes.h"
#include "AdvancedAnimation.h"
#include "GpuParticle.h"
#include <vector>
#include <random>
#include "Sprite.h"
#include "PostProcess.h"
#include <memory>
#include <array>
#include <wrl.h>
#include <windows.h>
#include "ParticleManager.h"

/// <summary>
/// CPU 側で管理するパーティクル1粒分の状態構造体。
/// </summary>
struct Particle {
    myEngine::EulerTransform transform;
    myEngine::Vector3 velocity;
    myEngine::Vector4 color;
    float lifeTime;
    float currentTime;
    myEngine::Matrix4x4 uvTransform;
};

/// <summary>
/// GPU インスタンシング描画用にシェーダへ転送するパーティクル1粒分の行列・色構造体。
/// </summary>
struct ParticleForGPU {
    myEngine::Matrix4x4 WVP;
    myEngine::Matrix4x4 World;
    myEngine::Vector4 color;
    myEngine::Matrix4x4 uvTransform;
};

/// <summary>
/// カメラのワールド座標をシェーダへ渡す定数バッファ構造体。
/// </summary>
struct CameraDataCB {
    myEngine::Vector3 worldPosition;
    float padding;
};

/// <summary>
/// パーティクルエフェクトの挙動種別。
/// </summary>
enum ParticleType {
    kTypeExplosion,
    kTypeFountain,
    kTypeSpiral,
    kTypeRain,
    kTypeHit,
    kTypeRing,
    kTypeCylinder,
    kTypeJetExhaust,
    kTypeStardust
};

/// <summary>
/// ゲームプレイシーン内のカメラ・自機操作モード。
/// </summary>
enum class SceneMode {
    kMouse,
    kCamera,
    kFighter
};

/// <summary>
/// 自機が発射する弾1発分の位置・速度・寿命を保持する構造体。
/// </summary>
struct Bullet {
    myEngine::Vector3 position;
    myEngine::Vector3 velocity;
    float lifeTime;
    float currentTime;
};

/// <summary>
/// レールシューティング本編・ボス戦・各種エフェクトデモ・外部パラメータ連携を統括するメインゲームシーンクラス。
/// </summary>
class GamePlayScene : public myEngine::BaseScene {
public:
    /// <summary>
    /// シーンの初期化・終了・更新・描画を行います。
    /// </summary>
    void Initialize() override;
    void Finalize() override;
    void Update() override;
    void Draw() override;

    /// <summary>
    /// タイトル背景モードの設定・取得および遷移時のブースト演出を開始します。
    /// </summary>
    void SetTitleMode(bool isTitle) { isTitleMode_ = isTitle; }
    bool IsTitleMode() const { return isTitleMode_; }
    void TriggerTitleTransitionBoost();

    /// <summary>
    /// ロード遷移演出で機体が重なるためのターゲット変換情報を取得します。
    /// </summary>
    bool GetTransitionPlayerTarget(
        myEngine::Matrix4x4& outFighterWorld,
        myEngine::Matrix4x4& outViewProj,
        myEngine::Vector3& outCamPos,
        myEngine::Vector3& outCamForward,
        myEngine::Vector3& outCamUp,
        myEngine::Vector3& outFighterPos) const override;

    /// <summary>
    /// Audio クラスの音声再生を呼び出すラッパー関数です。
    /// </summary>
    void PlaySE(const myEngine::SoundData& soundData, bool loop = false, float volume = 1.0f);

    /// <summary>
    /// ヒットエフェクトショーケース（デモモード）の更新・描画・発射・プリセット適用を行います。
    /// </summary>
    void UpdateDemo(float deltaTime);
    void DrawDemo();
    void EmitHitEffect(const myEngine::Vector3& pos);
    void ApplyPreset(int presetIndex);

private:
    /// <summary>
    /// ヒットエフェクトプリセット1件分のデータ構造体（データドリブン＆外部ファイル連携用）。
    /// </summary>
    struct EffectPresetData {
        myEngine::Vector3 baseColor = { 1.0f, 0.6f, 0.1f };
        int particleCount = 60;
        float particleSpeed = 15.0f;
        float gravity = 0.0f;
        float cameraShakeIntensity = 1.5f;
        float cameraShakeTimeMax = 0.30f;
        float hitstopTimeMax = 0.08f;
        bool useRadialBlur = true;
        float maxBlurWidth = 0.04f;
        bool useImpactFlash = true;
        myEngine::Vector4 flashColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    };

    /// <summary>
    /// ボスの左右対称な脚ペア1組分の配置設定構造体。
    /// </summary>
    struct BossLegPairConfig {
        myEngine::Vector3 pos = { 0.0f, 0.0f, 0.0f };
        float rotY = 0.0f;
    };

    static constexpr int kEffectPresetCount = 10;
    static constexpr int kBossAreaCount = 3;
    static constexpr int kBossLegPairCount = 4;
    static constexpr float kBossAreaUvX[kBossAreaCount] = { 0.16f, 0.5f, 0.84f };
    static constexpr float kBossAreaWorldX[kBossAreaCount] = { -30.0f, 0.0f, 30.0f };
    static constexpr float kBossBaseZOffset = 169.0f;
    static constexpr float kBossApproachZOffset = 65.0f;
    static constexpr float kFighterHeightOffset = 17.0f;

    /// <summary>
    /// ポストプロセスをバックバッファへ適用してフルスクリーン描画します。
    /// </summary>
    void ApplyPostProcess(ID3D12GraphicsCommandList* commandList);

    /// <summary>
    /// リプレイCSV録画を開始し、ヘッダー行を書き出します。
    /// </summary>
    void StartReplayRecording();

    /// <summary>
    /// エフェクトプリセットのデフォルトテーブルを初期化します。
    /// </summary>
    void InitializeDefaultEffectPresets();

    /// <summary>
    /// 外部ファイルからエフェクトプリセットを読み込みます。
    /// </summary>
    void LoadEffectPresetsFromFile(const std::string& filePath = "Resources/effect_presets.txt");

    /// <summary>
    /// 現在のエフェクトプリセット一覧を外部ファイルへ保存します。
    /// </summary>
    void SaveEffectPresetsToFile(const std::string& filePath = "Resources/effect_presets.txt") const;

    /// <summary>
    /// 外部ファイルからゲームバランス・ボス調整パラメータを読み込みます。
    /// </summary>
    void LoadGameParamsFromFile(const std::string& filePath = "Resources/game_params.txt");

    /// <summary>
    /// 現在のゲームバランス・ボス調整パラメータを外部ファイルへ保存します。
    /// </summary>
    void SaveGameParamsToFile(const std::string& filePath = "Resources/game_params.txt") const;

    /// <summary>
    /// 最終直線区間の床・ビル・街灯をカメラ進行に合わせて前方へシームレスに循環配置します。
    /// </summary>
    void RecycleStraightStageObjects(float refCamZ);

    std::array<EffectPresetData, kEffectPresetCount> effectPresets_{};

private:
    myEngine::DirectXCommon* dxCommon_ = nullptr;
    myEngine::Input* input_ = nullptr;

    std::unique_ptr<myEngine::Audio> audio_;
    myEngine::GraphicsPipeline* graphicsPipeline_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> srvDescriptorHeap_;

    std::unique_ptr<myEngine::Camera> camera_;
    std::unique_ptr<myEngine::Model> particleModel_;
    std::unique_ptr<myEngine::Model> ringModel_;
    std::unique_ptr<myEngine::Model> cylinderModel_;

    std::unique_ptr<myEngine::Model> playerModel_;
    std::unique_ptr<myEngine::Model> fighterModel_;
    std::unique_ptr<myEngine::Model> enemyModel_;
    std::unique_ptr<myEngine::Skybox> skybox_;

    std::mt19937 randomEngine_;
    std::vector<Particle> particles_;

    Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource_;
    ParticleForGPU* instancingData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> spriteInstancingResource_;
    ParticleForGPU* spriteInstancingData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> textureResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> textTextureResource_;

    Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> textIntermediateResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> gradationTextureResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> gradationIntermediateResource_;

    D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU_;
    D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU_;
    D3D12_GPU_DESCRIPTOR_HANDLE textSrvHandleGPU_;
    D3D12_GPU_DESCRIPTOR_HANDLE spriteInstancingSrvHandleGPU_;
    D3D12_GPU_DESCRIPTOR_HANDLE gradationSrvHandleGPU_;
    D3D12_GPU_DESCRIPTOR_HANDLE aimingSrvHandleGPU_;
    D3D12_GPU_DESCRIPTOR_HANDLE aimingInstancingSrvHandleGPU_;

    Microsoft::WRL::ComPtr<ID3D12Resource> aimingInstancingResource_;
    ParticleForGPU* aimingInstancingData_ = nullptr;
    
    /// <summary>
    /// 照準レティクル用の軽量マテリアル定数バッファ構造体。
    /// </summary>
    struct Material {
        myEngine::Vector4 color;
        myEngine::Matrix4x4 uvTransform;
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> reticleMaterialResource_;
    Material* reticleMaterialData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> transformResource_;
    myEngine::TransformationMatrix* transformData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
    myEngine::DirectionalLight* directionalLightData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> cameraResource_;
    CameraDataCB* cameraDataCB_ = nullptr;

    const uint32_t kNumInstances = 2000;
    const uint32_t kSpriteInstanceCount = 1;
    const uint32_t kRingInstanceCount = 100;
    const uint32_t kCylinderInstanceCount = 50;
    UINT descriptorSizeSRV_ = 0;

    int currentEffect_ = kTypeExplosion;
    myEngine::Vector3 emitterPos_ = { 0.0f, 0.0f, 0.0f };
    bool useGravity_ = false;
    bool useAdditiveBlend_ = true;

    myEngine::SoundData bgmData_;
    myEngine::SoundData jumpSE_;

    SceneMode sceneMode_ = SceneMode::kFighter;
    SceneMode preDebugSceneMode_ = SceneMode::kFighter;
    float modelEnvCoefficient_ = 1.0f;
    float mouseSensitivity_ = 0.005f;
    myEngine::Vector2 spritePos_ = { 0.0f, 0.0f };

    bool showSimpleSkin_ = false;
    bool showAnimatedCube_ = false;
    bool showParticles_ = true;
    bool showSkybox_ = true;
    int skyboxType_ = 0; // 0: cobblestone, 1: airport
    bool showEnemies_ = true;

    // simpleSkin
    myEngine::AdvAnim::AnimatedModel cubeModel_;
    myEngine::AdvAnim::Animation cubeAnimation_;
    myEngine::AdvAnim::Skeleton cubeSkeleton_;
    myEngine::AdvAnim::SkinCluster cubeSkinCluster_;
    float cubeAnimationTime_ = 0.0f;
    std::unique_ptr<myEngine::Model> cubeRenderModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> cubeTransformResource_;
    myEngine::TransformationMatrix* cubeTransformData_ = nullptr;

    // AnimatedCube
    myEngine::AdvAnim::AnimatedModel animatedCubeModel_;
    myEngine::AdvAnim::Animation animatedCubeAnimation_;
    myEngine::AdvAnim::Skeleton animatedCubeSkeleton_;
    float animatedCubeAnimationTime_ = 0.0f;
    std::unique_ptr<myEngine::Model> animatedCubeRenderModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> animatedCubeTransformResource_;
    myEngine::TransformationMatrix* animatedCubeTransformData_ = nullptr;

    // デバッグ描画用
    std::unique_ptr<myEngine::Model> debugSphereModel_;
    std::unique_ptr<myEngine::Model> debugBoxModel_;
    static const uint32_t kMaxDebugInstances = 128;
    Microsoft::WRL::ComPtr<ID3D12Resource> debugTransformResources_[kMaxDebugInstances];
    myEngine::TransformationMatrix* debugTransformData_[kMaxDebugInstances] = { nullptr };
    uint32_t debugTransformIndex_ = 0;
    
    // ポストプロセスの種類
    enum PostProcessType {
        kNone,
        kGrayscale,
        kSepia,
        kVignette,
        kBoxFilter,
        kOutline,
        kRadialBlur,
        kDissolve,
        kRandom,
    };
    PostProcessType activePostProcess_ = kNone;

    /// <summary>
    /// ビネットポストプロセス用パラメータの定数バッファ構造体。
    /// </summary>
    struct VignetteParameter {
        float scale;
        float power;
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> vignetteParamResource_;
    VignetteParameter* vignetteParamData_ = nullptr;

    /// <summary>
    /// ボックスフィルタポストプロセス用パラメータの定数バッファ構造体。
    /// </summary>
    struct BoxFilterParameter {
        int32_t kernelSize;
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> boxFilterParamResource_;
    BoxFilterParameter* boxFilterParamData_ = nullptr;

    /// <summary>
    /// ラジアルブラーポストプロセス用パラメータの定数バッファ構造体。
    /// </summary>
    struct RadialBlurParameter {
        myEngine::Vector2 center;
        float blurWidth;
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> radialBlurParamResource_;
    RadialBlurParameter* radialBlurParamData_ = nullptr;

    /// <summary>
    /// ディゾルブポストプロセス用パラメータの定数バッファ構造体。
    /// </summary>
    struct DissolveParameter {
        float threshold;
        myEngine::Vector3 edgeColor;
        float edgeRange;
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> dissolveParamResource_;
    DissolveParameter* dissolveParamData_ = nullptr;

    /// <summary>
    /// ランダムノイズポストプロセス用パラメータの定数バッファ構造体。
    /// </summary>
    struct RandomParameter {
        float time;
        float noiseScale;
        float noiseStrength;
        float isColorNoise;
        float isMultiplyNoise;
        float padding[3];
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> randomParamResource_;
    RandomParameter* randomParamData_ = nullptr;
    float randomEffectTime_ = 0.0f;
    float randomNoiseScale_ = 100.0f;
    float randomNoiseStrength_ = 1.0f;
    float randomSpeed_ = 1.0f;
    bool randomIsColorNoise_ = false;
    int randomNoiseType_ = 0; // 0: TV Static, 1: Multiply
    bool isTransitioning_ = false;
    float transitionThreshold_ = 1.0f;
    uint32_t noise0SrvIndex_ = 0;
    uint32_t noise1SrvIndex_ = 0;
    uint32_t activeNoiseSrvIndex_ = 0; // 現在使用中のノイズ (0=noise0, 1=noise1)
    int selectedNoiseIndex_ = 1;       // ImGui Comboの選択インデックス
    Microsoft::WRL::ComPtr<ID3D12Resource> noise0Resource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> noise0IntermediateResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> noise1Resource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> noise1IntermediateResource_;

    std::unique_ptr<myEngine::GpuParticleManager> gpuParticleManager_;
    std::unique_ptr<myEngine::PostProcess> postProcess_;
    uint32_t depthSrvIndex_ = 0;

    /// <summary>
    /// 敵小隊のフォーメーション配置種別。
    /// </summary>
    enum class FormationType {
        kVShape,    // V字
        kCircle,    // 円形（丸）
        kLineX,     // 横一列
        kSlant,     // 斜め一列
        kCount
    };

    /// <summary>
    /// 敵小隊（グループ）の基準位置と隊形を保持する構造体。
    /// </summary>
    struct EnemyGroup {
        FormationType formation;
        float centerX; // 小隊の中心（レール左右方向の相対値）
        float centerY; // 小隊の中心（レール上方向の相対値）
        float centerZ; // 小隊の中心Z（互換性のため残留）
        float centerRailProgress; // レール累積距離基準の小隊中心位置
    };
    static const int kNumGroups = 2;       // 総グループ数
    static const int kEnemiesPerGroup = 5; // 1グループあたりの敵数

    /// <summary>
    /// OBB / AABB 当たり判定用のボックスコライダー構造体。
    /// </summary>
    struct BoxCollider {
        bool hasCollider = false;
        myEngine::Vector3 center = { 0.0f, 0.0f, 0.0f }; // ローカル座標での中心オフセット
        myEngine::Vector3 size = { 2.0f, 2.0f, 2.0f };   // コライダーサイズ (Blender側でのサイズ)
    };

    /// <summary>
    /// 雑魚敵1体分のステータス・位置・AI状態・フォーメーション情報を保持する構造体。
    /// </summary>
    struct Enemy {
        myEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 scale = { 1.0f, 1.0f, 1.0f };
        myEngine::Vector3 rotate = { 0.0f, 0.0f, 0.0f };
        bool isAlive = false;
        float radius = 0.0f;
        float hp = 0.0f;
        float maxHP = 0.0f;
        BoxCollider collider;

        // フォーメーション管理用メンバ
        int groupIndex = 0;      // 所属グループ (0~2)
        int memberIndex = 0;     // グループ内インデックス (0~4)
        myEngine::Vector3 localOffset = { 0.0f, 0.0f, 0.0f };

        // ── 追加：敵の自律移動・特攻用のメンバ ──
        enum class State {
            kSideWait, // 横側で待機する
            kAppear,   // 真ん中へ現れる (合流)
            kWander,   // 動きながら下がっていく
            kDive      // プレイヤーへ特攻する
        };
        State state = State::kSideWait;
        float stateTimer = 0.0f;     // 状態切り替え用のタイマー
        myEngine::Vector3 wanderAnchor = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 diveDirection = { 0.0f, 0.0f, 0.0f };
        float wanderPhase = 0.0f;    // ふわふわした動きを作るための位相値
        float speed = 0.0f;          // 移動速度
        float relativeZ = 120.0f;    // 追加：プレイヤーとの相対Z距離をキープするため
        myEngine::Vector3 appearStartPos = { 0.0f, 0.0f, 0.0f };      // 追加：出現合流開始時の初期位置を記憶するため
        // レール空間ベースの位置管理用フィールド
        float railProgress = 0.0f;          // レール上の累積距離（出現判定・積算用）
        float wanderAnchorRailProgress = 0.0f; // wanderAnchorのレール累積距離
        float wanderAnchorRelX = 0.0f;      // wanderAnchorのレール左右方向相対値
        float wanderAnchorRelY = 0.0f;      // wanderAnchorのレール上方向相対値
    };
    static const int kMaxEnemies = 30; // 最大敵数を30に拡張
    std::vector<Enemy> enemies_;
    EnemyGroup enemyGroups_[kNumGroups];
    Microsoft::WRL::ComPtr<ID3D12Resource> enemyTransformResources_[kMaxEnemies];
    myEngine::TransformationMatrix* enemyTransformData_[kMaxEnemies] = { nullptr };
    int activeGroupIndex_ = 0; // 追加：現在出現中のアクティブなグループインデックス

    /// <summary>
    /// 指定された敵グループに現在のフォーメーション配置を適用し、または前方に再出現させます。
    /// </summary>
    void ApplyGroupFormation(int groupIndex);
    void RespawnEnemyGroup(int groupIndex, float playerZ);

    std::unique_ptr<myEngine::ParticleManager> particleManager_;

    /// <summary>
    /// 背景ビル1棟分の配置・階層・破壊物理・描画最適化用キャッシュを保持する構造体。
    /// </summary>
    struct Building {
        myEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 scale = { 1.0f, 1.0f, 1.0f };
        myEngine::Vector3 rotate = { 0.0f, 0.0f, 0.0f };
        int floors = 0; // 階数
        bool isDestroyed = false;          // 破壊中フラグ
        BoxCollider collider;
        myEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };     // 吹き飛び速度
        myEngine::Vector3 rotationSpeed = { 0.0f, 0.0f, 0.0f }; // 回転速度
        float destroyTimer = 0.0f;         // 破壊経過タイマー
        float originalX = 0.0f;            // 初期X位置の記憶
        float originalY = -20.0f;          // 初期Y位置(底面)の記憶
        float originalZ = 0.0f;            // 初期Z位置の記憶（直線区間ループ復元用）
        myEngine::Vector3 originalRotate = { 0.0f, 0.0f, 0.0f }; // 初期回転の記憶（破壊後の復元用）
        int originalFloors = 0;            // 初期階数の記憶
        int cbIndexStart = -1;             // 割り振られたCBバッファの開始インデックス
        int cbCount = 0;                   // 使用するCBバッファ数 (近距離はfloors個、遠距離/ダミーは1個)
        bool isNearCourseColumn = false;   // コース中央および隣接列(±45m, ±85m)のビルフラグ(詳細描画対象)
        bool isStraightLoopTarget = false; // 最終直線区間の無限循環対象フラグ
        float railProgress = -1.0f;        // レール上の累積進行度（オブジェクトプール管理用）
        std::vector<myEngine::Matrix4x4> cachedDetailWorldMatrices;
        myEngine::Matrix4x4 cachedIntegratedWorldMatrix = myEngine::MakeIdentity4x4();
        bool isWorldMatrixCached = false;
    };
    static const int kMaxBuildings = 8000;
    static const int kMaxBuildingCBs = 30000;
    std::vector<Building> buildings_;
    std::unique_ptr<myEngine::Model> buildingModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> buildingTransformBufferResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> buildingTransformResources_[kMaxBuildingCBs];
    myEngine::TransformationMatrix* buildingTransformData_[kMaxBuildingCBs] = { nullptr };

    // GPUParticle 破片バースト放出用 (Draw()内の設定済みディスクリプタヒープ上で安全にDispatchするためキューイング)
    bool triggerDebrisEmit_ = false;
    myEngine::Vector3 debrisEmitPos_ = { 0.0f, 0.0f, 0.0f };
    uint32_t debrisEmitCount_ = 30000;

    // 床(Plane)用
    std::unique_ptr<myEngine::Model> floorModel_;
    static const int kNumFloors = 4000; // scene_layout.txt から読み込む床タイルの最大保持バッファ数
    int numLoadedFloors_ = 0;           // 実際に scene_layout.txt からインポートされた床タイルの個数
    myEngine::Vector3 floorPositions_[kNumFloors];
    myEngine::Vector3 floorRotations_[kNumFloors];
    int floorLanes_[kNumFloors];
    int floorIsJuziro_[kNumFloors] = { 0 };
    bool floorIsStraightLoopTarget_[kNumFloors] = { false };
    float floorProgresses_[kNumFloors];
    Microsoft::WRL::ComPtr<ID3D12Resource> floorTransformBufferResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> floorTransformResources_[kNumFloors];
    myEngine::TransformationMatrix* floorTransformData_[kNumFloors] = { nullptr };
    std::vector<myEngine::Matrix4x4> floorWorldMatrices_;
    bool floorWorldMatricesInitialized_ = false;

    // 広域地面ベース (Ground Base Plane) 用
    Microsoft::WRL::ComPtr<ID3D12Resource> groundBaseTransformResource_;
    myEngine::TransformationMatrix* groundBaseTransformData_ = nullptr;

    // 街灯 (Street Lamp) & 夜ステージ用ライトバッファ
    static constexpr int kMaxStreetLamps = 8000;
    /// <summary>
    /// 街灯オブジェクト1本分の配置と吹き飛び物理状態を保持する構造体。
    /// </summary>
    struct StreetLampInstance {
        myEngine::Vector3 position;
        myEngine::Vector3 originalPos = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 lightPos;
        myEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 rotation = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 angVel   = { 0.0f, 0.0f, 0.0f };
        bool isBlown = false;
        bool isGone  = false;
        bool isStraightLoopTarget = false;
    };
    std::unique_ptr<myEngine::Model> streetLampModel_;
    std::unique_ptr<myEngine::Model> streetLampLodModel_;
    std::vector<StreetLampInstance> streetLamps_;
    Microsoft::WRL::ComPtr<ID3D12Resource> streetLampTransformBufferResource_;
    myEngine::TransformationMatrix* streetLampTransformData_[kMaxStreetLamps] = { nullptr };
    Microsoft::WRL::ComPtr<ID3D12Resource> buildingLightResource_;
    myEngine::DirectionalLight* buildingLightData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> streetLampLightResource_;
    myEngine::DirectionalLight* streetLampLightData_ = nullptr;

    // 床・ビル用の追加定数
    static constexpr float kFloorSizeZ = 100.0f;
    static constexpr float kBuildingInterval = 80.0f;
    static constexpr float kFloorHeight = 10.0f;
    static constexpr float kFloorY = -20.0f;

    // 描画最適化・距離カリング用定数
    static constexpr float kBuildingCullBackDist = 120.0f;   // カメラ後方カリング距離
    static constexpr float kBuildingCullFarDist  = 1800.0f;  // カメラ前方カリング距離
    static constexpr float kBuildingDetailDist   = 250.0f;   // 各階個別に詳細描画する近距離閾値（これより遠いビルは1棟1ドローコール化）
    static constexpr float kFloorCullBackDist    = 120.0f;   // 床タイルカメラ後方カリング距離
    static constexpr float kFloorCullFarDist     = 2200.0f;  // 床タイルカメラ前方カリング距離

    // 最終直線区間のシームレス無限接続用定数（300m十字路周期 × 14 = 4200m で隙間・重なり0mで接続）
    static constexpr float kStraightLoopStartZ = 2150.0f;           // 循環対象とする直線区間の開始Z座標（z=2100十字路の直後）
    static constexpr float kStraightLoopLength = 4200.0f;           // 循環周期（z=2200..6300の42列 = 4200m）
    static constexpr float kStraightLoopRecycleBehindDist = 450.0f; // カメラ後方この距離を通過したら前方へシームレスに再配置

    // roadScale の回転後の意味: X → Z方向（奥行き）, Y → X方向（幅）
    // plane.objは -1～+1 = 2ユニット幅なので、実ワールド長 = Xスケール × 2
    static constexpr float kRoadDepthScale  = 50.5f;  // Z方向のスケール（50.5f * 2 = 101.0m長。100mピッチに対し1m微小オーバーラップさせて目地隙間を消滅）
    static constexpr float kRoadWidthScale  = 40.0f;  // Yスケール（元の道路幅・テクスチャ割り付けなし）
    // plane.obj幅 = 2ユニットなので、実際ワールド幅 = kRoadWidthScale * 2 = 80m
    // 左右列のXオフセット: 中央からタイル1枚分（=80m）ずらして並べる
    static constexpr float kRoadColumnXOffset = 80.0f; // 列間X方向間隔（実ワールド幅に一致させて隙間をなくす）

    // 背景雲UVスクロール速度定数
    static constexpr float kBgUvScrollSpeedX = 0.016f; // X方向スクロール速度（1秒あたりのUVオフセット）
    static constexpr float kBgUvScrollSpeedY = 0.000f; // Y方向スクロール速度（1秒あたりのUVオフセット）

    // 天球(SkyDome)用定数
    // 半径を大きくするほどカメラから見た各ポリゴンの角度が小さくなり折れ目が目立たなくなる
    static constexpr float kSkydomeScale   = 3000000.0f; // 天球半径（FarClip 5000000 以内に十分大きく）
    static constexpr int   kNumSkyTextures = 2;         // 天球テクスチャ数（Green / Red）

    // 自機オフセットの定数
    static constexpr float kFighterYOffset = -3.0f;
    static constexpr float kMaxRollAngle = 0.6f;

    // 特攻すり抜け衝突判定用の定数
    static constexpr float kDiveCollisionFrameMovementScale = 0.75f;
    static constexpr float kDiveCollisionZBuffer = 3.0f;

    // 天球(SkyDome)用
    std::unique_ptr<myEngine::Model> skydomeModel_;                          // 天球モデル
    Microsoft::WRL::ComPtr<ID3D12Resource> skydomeTransformRes_;   // 変換行列バッファ
    myEngine::TransformationMatrix* skydomeTransformData_ = nullptr;         // 変換行列マップポインタ
    int activeBackgroundTex_ = 0;  // 0: Green(haikei/Green.png), 1: Red(haikei/Red.png)
    float bgUvScrollX_ = 0.0f;     // X方向UVスクロール量（天球内側での雲の流れ）
    float bgUvScrollY_ = 0.0f;     // Y方向UVスクロール量

    /// <summary>
    /// 夜空・雲背景シェーダ用の定数バッファ構造体。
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
    float nightSkyTime_ = 0.0f;

    /// <summary>
    /// デバッグ用にスケルトンのジョイントとボーンを球・ボックスモデルで描画します。
    /// </summary>
    void DrawSkeleton(const myEngine::AdvAnim::Skeleton& skeleton, const myEngine::Matrix4x4& baseWorldMatrix);
    
    // プレイヤーの戦闘機用
    float playerRotationRoll_ = 0.0f;
    float playerRotationPitch_ = 0.0f;
    Microsoft::WRL::ComPtr<ID3D12Resource> fighterTransformResource_;
    myEngine::TransformationMatrix* fighterTransformData_ = nullptr;

    // プレイヤーのワールドZ座標（カメラと分離して独立管理）
    float fighterWorldZ_ = 0.0f;           // プレイヤーのワールドZ座標

    // バレルロール（左Shiftキーで360度ロール）
    bool isBarrelRolling_ = false;          // バレルロール中フラグ
    float barrelRollTimer_ = 0.0f;         // ロール進行タイマー
    static constexpr float kBarrelRollDuration = 0.65f; // ロール完了までの秒数

    // 弾管理
    static const uint32_t kMaxBullets = 60;
    std::vector<Bullet> playerBullets_;
    Microsoft::WRL::ComPtr<ID3D12Resource> bulletTransformResources_[kMaxBullets];
    myEngine::TransformationMatrix* bulletTransformData_[kMaxBullets] = { nullptr };

    // エイムアシスト用：プレイヤーのレール相対空間(Right, Up, Forward)で補間されるレティクル位置
    myEngine::Vector3 aimReticlePos_ = { 0.0f, 0.0f, 120.0f };
    myEngine::Vector4 aimReticleColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };

    // ブーストRadialBlur用
    bool isBoosting_ = false;                  // ブースト動作中フラグ
    float boostBlurWidth_ = 0.0f;              // 現在のブラー強度（0.0〜kBoostBlurMax）
    float boostForwardSpeed_ = 120.0f;          // 現在の前進速度（ブースト中に増加）
    static constexpr float kBoostBlurMax = 0.05f;   // ブースト時の最大ブラー幅
    static constexpr float kBoostBlurFadeIn  = 4.0f; // フェードイン速度
    static constexpr float kBoostBlurFadeOut = 3.0f; // フェードアウト速度
    static constexpr float kBoostSpeedMax  = 480.0f;  // ブースト時最大速度
    static constexpr float kNormalSpeed    = 120.0f;  // 通常速度

public:
    /// <summary>
    /// ゲーム本編の進行フェーズ種別。
    /// </summary>
    enum class GamePhase {
        kPhase1,
        kPhase2,
        kBossFight
    };

private:
    // フェーズ管理用
    GamePhase currentPhase_ = GamePhase::kPhase1; // 初期値フェーズ1スタート
    float phaseTimer_ = 0.0f;
    static constexpr float kPhaseDuration = 10.0f; // 1フェーズの継続時間 (秒)

    // フェーズ表示演出（高速ブースト＆ソニックブーム演出）用メンバ変数
    static constexpr float kPhaseIntroDuration = 2.4f;
    std::unique_ptr<myEngine::Sprite> phaseIntroSprite_;
    std::unique_ptr<myEngine::Sprite> numberIntroSprite_;
    std::unique_ptr<myEngine::Sprite> phaseIntroGhostSprites_[2];
    std::unique_ptr<myEngine::Sprite> numberIntroGhostSprites_[2];
    std::unique_ptr<myEngine::Sprite> phaseIntroBandSprites_[6];
    std::unique_ptr<myEngine::Sprite> phaseIntroStreakSprites_[8];
    std::unique_ptr<myEngine::Sprite> phaseIntroGlowSprites_[2];
    float phaseIntroTimer_ = -1.0f;
    int phaseIntroNum_ = 1;
    bool hasTriggeredPhaseImpact_ = false;
    bool hasTriggeredPhaseExit_ = false;
    /// <summary>
    /// フェーズ開始カットイン演出タイマーを初期化して開始します。
    /// </summary>
    void StartPhaseIntro(int phaseNum);

    // ボス登場演出と画面シェイクの制御用メンバ変数
    float bossAppearanceTimer_ = -1.0f;
    float cameraShake_ = 0.0f;
    bool isBossLanded_ = false;
    bool isBossRoared_ = false;
    bool hasEmittedRoarSlam_ = false;
    bool hasEmittedJumpStart_ = false;
    bool hasEmittedJumpEnd_ = false;

    // ボス登場WARNING演出用スプライト・タイマー
    std::unique_ptr<myEngine::Sprite> warningTextSprite_;
    std::unique_ptr<myEngine::Sprite> warningTextGhostSprites_[3];
    std::unique_ptr<myEngine::Sprite> warningTapeTopSprite_;
    std::unique_ptr<myEngine::Sprite> warningTapeBottomSprite_;
    std::unique_ptr<myEngine::Sprite> warningTapeTopSprites_[4];
    std::unique_ptr<myEngine::Sprite> warningTapeBottomSprites_[4];
    std::unique_ptr<myEngine::Sprite> warningFrameSprite_;
    std::unique_ptr<myEngine::Sprite> warningRedOverlaySprite_;
    std::unique_ptr<myEngine::Sprite> bossDefeatTextSprite_;
    std::unique_ptr<myEngine::Sprite> bossDefeatTextGhostSprites_[2];
    float warningScrollOffset_ = 0.0f;
    int warningLastBeatIndex_ = -1;

    // 蜘蛛ボス用モデル
    std::unique_ptr<myEngine::Model> bossBodyModel_;
    std::unique_ptr<myEngine::Model> bossLegModel_;

    // 蜘蛛ボス用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> bossBodyTransformResource_;
    myEngine::TransformationMatrix* bossBodyTransformData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> bossLegTransformResources_[8];
    myEngine::TransformationMatrix* bossLegTransformData_[8] = { nullptr };
    Microsoft::WRL::ComPtr<ID3D12Resource> bossLightResource_;
    myEngine::DirectionalLight* bossLightData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> floorLightResource_;
    myEngine::DirectionalLight* floorLightData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> enemyLightResource_;
    myEngine::DirectionalLight* enemyLightData_ = nullptr;
    float enemyFlapTime_ = 0.0f;
    bool introMiniSpiderVisible_[8] = { false };
    Microsoft::WRL::ComPtr<ID3D12Resource> cocoonInnerTransformResource_;
    myEngine::TransformationMatrix* cocoonInnerTransformData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> cocoonOuterTransformResource_;
    myEngine::TransformationMatrix* cocoonOuterTransformData_ = nullptr;
    bool isIntroCocoonVisible_ = false;
    float introCocoonAlpha_ = 1.0f;
    std::unique_ptr<myEngine::Model> cocoonModel_;
    static constexpr int kMaxVerletSilks = 24;
    static constexpr int kSilkNodesPerStrand = 12;
    /// <summary>
    /// Verlet 積分で物理シミュレーションする蜘蛛の糸1本分のノード配列構造体。
    /// </summary>
    struct VerletSilkStrand {
        myEngine::Vector3 pos[kSilkNodesPerStrand]{};
        myEngine::Vector3 prevPos[kSilkNodesPerStrand]{};
        float restSegLen = 1.0f;
        float thickness = 0.14f;
        bool pinnedStart = true;
        bool pinnedEnd = true;
        bool active = false;
    };
    VerletSilkStrand verletSilks_[kMaxVerletSilks]{};
    bool isVerletSilksInitialized_ = false;
    std::unique_ptr<myEngine::Model> silkRibbonModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> silkRibbonTransformResource_;
    myEngine::TransformationMatrix* silkRibbonTransformData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> silkLightResource_;
    myEngine::DirectionalLight* silkLightData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> cocoonLightResource_;
    myEngine::DirectionalLight* cocoonLightData_ = nullptr;
    myEngine::Vector4 floorCracks_[8] = {};
    int floorCrackWriteIdx_ = 0;

    // 蜘蛛ボス調整パラメータ (ImGuiで調整可能)
    float bossScale_ = 4.5f;           // 全体の基本スケール
    float bossBodyScale_ = 58.8f;       // 胴体ボディ(big+Spider.obj)専用の独立スケール
    float bossLegScale_ = 46.36f;        // 足モデル(big+spider+arm.obj)専用の独立スケール
    float bossZOffset_ = 169.0f;       // プレイヤーとの距離
    float bossYOffset_ = 18.0f;       // 接地高さ
    float bossBodyRotY_ = 273.0f;      // ボス胴体のY回転(プレイヤーに向けるため)
    myEngine::Vector3 bossWebFireOffset_ = { 0.0f, 27.0f, 36.0f }; // 蜘蛛の糸（ビーム）発射位置のオフセット (お尻)
    
    // 左右対称な4対の足の配置パラメータ（データ配列で管理）
    std::array<BossLegPairConfig, kBossLegPairCount> bossLegPairs_ = {{
        { { 3.35f, -2.85f, 1.50f },  120.0f }, // Pair 0 (Front)
        { { 2.50f, -2.55f, 1.75f },  160.0f }, // Pair 1 (Mid-Front)
        { { 1.65f, -2.15f, 1.85f }, -160.0f }, // Pair 2 (Mid-Back)
        { { 0.80f, -1.70f, 1.65f }, -120.0f }, // Pair 3 (Back)
    }};

    // 歩行アニメーション制御用パラメータ (上下の足踏みに加えて、足同士がぶつからない範囲で横・前後へしっかり動かす)
    float bossLegSwingSpeed_ = 5.6f;    // 歩行の速さ
    float bossLegSwingRange_ = 0.22f;   // 横・前後のスイング振れ幅（40度間隔の扇状配置により隣り合う足とぶつからない最大可動域）
    float bossLegLiftRange_ = 7.80f;    // 上下の足踏みリフト量（横移動とバランス良く連動して足踏みする高さ）
    float bossTime_ = 0.0f;            // アニメーション用タイマー

    // 蜘蛛ボスの足ピボット位置 (ローカル座標での根本位置)
    float bossLegPivotY_ = 0.08f;
    float bossLegPivotZ_ = 0.45f;

    // 蜘蛛ボスの胴体の揺れパラメータ (真ん中の胴体が止まって見えないよう、足踏みに連動してダイナミックに揺らす)
    float bossBodyBounceRange_ = 3.20f;  // 胴体の上下の重厚な揺れ幅(メートル)
    float bossBodyRollRange_ = 7.5f;    // 胴体の左右のロール角(度)

    // 地面ひび割れ＆交差点（十字路）タイル管理
    D3D12_GPU_DESCRIPTOR_HANDLE crossroadSrvHandleGPU_ = {};
    float bossStepCrackTimer_ = 0.0f;


    // HP・衝突判定関連のメンバ変数
    float playerHP_ = 100.0f;
    float playerMaxHP_ = 100.0f;
    float bossHP_ = 1000.0f;
    float bossMaxHP_ = 1000.0f;
    float bossCollisionRadius_ = 18.0f;

    // HPバー（スプライト）描画用
    static const uint32_t kHpBarInstanceCount = 5;
    Microsoft::WRL::ComPtr<ID3D12Resource> hpBarInstancingResource_;
    ParticleForGPU* hpBarInstancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE hpBarInstancingSrvHandleGPU_{};

    // HPVisual（HPバーの滑らかな減少アニメーション用）
    float playerHPVisual_ = 100.0f;
    float bossHPVisual_ = 1000.0f;

    // ボス行動AI
    enum class BossActionState {
        kIdle,          // 待機/移動
        kLegAttack,     // 足で殴る
        kLaserAttack,   // 糸レーザー照射
        kWebAttack,     // 蜘蛛の巣弾
        kBuildingAttack,// なぎ倒しビル投げ
    };
    BossActionState bossActionState_ = BossActionState::kIdle;
    float bossActionTimer_ = 0.0f;
    int bossAttackTargetArea_ = 1;      // ボスが狙うエリア (0: 左, 1: 中央, 2: 右)
    bool isBossAttackTargetLocked_ = false; // ターゲットエリアが確定したかどうか
    float bossLaserTimer_ = 0.0f;

    // プレイヤーの移動速度デバフタイマーおよび画面蜘蛛の巣効果タイマー
    float playerSpeedDebuffTimer_ = 0.0f;
    float screenWebTimer_ = 0.0f;

    /// <summary>
    /// ボスが発射する蜘蛛の巣弾1発分の状態構造体。
    /// </summary>
    struct WebBullet {
        myEngine::Vector3 position;
        myEngine::Vector3 velocity;
        float radius;
        bool isAlive;
    };
    static const int kMaxWebBullets = 5;
    std::vector<WebBullet> bossWebBullets_;

    // 蜘蛛の巣弾(3D)用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> webBulletInstancingResource_;
    ParticleForGPU* webBulletInstancingData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE webBulletInstancingSrvHandleGPU_{};

    /// <summary>
    /// ボスがなき倒して投げつけるビルの物理・当たり判定状態構造体。
    /// </summary>
    struct ThrownBuilding {
        myEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 rotate = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 rotationSpeed = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 scale = { 10.0f, 30.0f, 10.0f };
        float radius = 18.0f;
        bool isAlive = false;
        float timer = 0.0f;
        float alpha = 1.0f;
    };
    ThrownBuilding bossThrownBuilding_;
    Microsoft::WRL::ComPtr<ID3D12Resource> bossThrownBuildingTransformResource_;
    myEngine::TransformationMatrix* bossThrownBuildingTransformData_ = nullptr;

    // 画面蜘蛛の巣(2D)用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> screenWebTransformResource_;
    ParticleForGPU* screenWebTransformData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE screenWebSrvHandleGPU_{};

    // 蜘蛛の巣テクスチャのSRVハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE spiderWebSrvHandleGPU_{};
    // ボス近接攻撃用・邪悪なオーラテクスチャのSRVハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE evilAuraSrvHandleGPU_{};

    // プレイヤーパラメータ
    float playerLimitX_ = 36.0f;
    float playerLimitY_ = 12.0f;
    float playerCollisionRadius_ = 2.0f;
    float playerSpeedX_ = 35.0f;
    float playerSpeedY_ = 20.0f;

    // ── ヒットエフェクト・デモ用メンバ変数 ──
    bool isDemoMode_ = false;                 // デモモードフラグ
    bool isTitleMode_ = false;                // タイトル背景モードフラグ
    bool isTitleTransitioning_ = false;       // タイトル遷移演出フラグ
    myEngine::Vector3 titleCamFocus_ = { 0.0f, 0.0f, 0.0f }; // タイトル空撮カメラの現在注視点
    bool isTitleCamFocusInit_ = false;        // タイトル空撮カメラ注視点の初期化済みフラグ
    bool bossLegWasAerial_[8] = { false };    // 前フレームで各脚が空中ステップ中だったか（接地瞬間の地割れ発生用）
    float titleBossBaseLiftY_ = 0.0f;         // 接地補正による上下の弾みを防ぐための安定した基準持ち上げ量
    myEngine::Vector3 transitionStartCamPos_ = { 0.0f, 0.0f, 0.0f }; // 遷移開始時のカメラ座標
    myEngine::Vector3 transitionStartCamRot_ = { 0.0f, 0.0f, 0.0f }; // 遷移開始時のカメラ回転
    float titleTransitionTimer_ = 0.0f;             // タイトル遷移アングル補間タイマー
    bool autoPlay_ = true;                  // オートデモ再生フラグ
    float autoPlayTimer_ = 0.0f;             // オートデモタイマー
    float autoPlayInterval_ = 1.0f;          // オートデモ間隔 (秒)

    // カメラシェイク
    myEngine::Vector3 cameraBasePos_ = { 0.0f, 6.0f, -25.0f }; // カメラ基準座標
    myEngine::Vector3 cameraBaseRot_ = { 0.15f, 0.0f, 0.0f };  // カメラ基準回転
    float cameraShakeIntensity_ = 1.5f;      // シェイク基本強度
    float cameraShakeTimeMax_ = 0.35f;       // シェイク時間 (秒)
    float cameraShakeTimer_ = 0.0f;          // 現在のシェイクタイマー
    myEngine::Vector3 cameraShakeOffset_ = { 0.0f, 0.0f, 0.0f }; // シェイクオフセット値
    float activeShakeIntensity_ = 0.0f;      // 現在適用されているシェイク強度

    // ヒットストップ
    float hitstopTimeMax_ = 0.08f;           // ヒットストップ時間 (秒)
    float hitstopTimer_ = 0.0f;              // 現在のヒットストップタイマー

    // 画面インパクトフラッシュ (Color Flash)
    bool useImpactFlash_ = true;             // フラッシュ有効フラグ
    float flashAlpha_ = 0.0f;                // フラッシュ不透明度 (0.0〜1.0)
    myEngine::Vector4 flashColor_ = { 1.0f, 1.0f, 1.0f, 1.0f }; // フラッシュ色

    // ラジアルブラー
    bool useRadialBlur_ = true;              // ラジアルブラー有効フラグ
    float blurIntensity_ = 0.0f;             // 現在のブラー強度
    float maxBlurWidth_ = 0.04f;             // 最大ブラー幅

    // エフェクト調整パラメータ (ImGui)
    int selectedEffectPreset_ = 1;           // 選択中プリセット (0: 通常, 1: 火炎, 2: 雷撃, 3: 斬撃, 4: 重力)
    int effectParticleCount_ = 60;           // パーティクル射出数
    float effectParticleSpeed_ = 15.0f;      // パーティクル初期速度
    float effectGravity_ = 0.0f;             // パーティクル重力影響度
    myEngine::Vector3 effectBaseColor_ = { 1.0f, 0.6f, 0.1f }; // エフェクトベースカラー

    // 標的（ターゲット）とプレイヤーの位置設定
    myEngine::Vector3 targetPos_ = { 0.0f, 0.0f, 15.0f }; // 標的座標
    myEngine::Vector3 playerPos_ = { 0.0f, -3.0f, -5.0f }; // プレイヤー座標

    /// <summary>
    /// デモモード用の射撃ビーム1発分の構造体。
    /// </summary>
    struct ShotBeam {
        myEngine::Vector3 position;
        myEngine::Vector3 velocity;
        bool isAlive;
    };
    static const int kMaxShotBeams = 10;
    std::vector<ShotBeam> shotBeams_;
    
    // スプライト描画に必要な定数バッファ (フラッシュ用)
    Microsoft::WRL::ComPtr<ID3D12Resource> flashMaterialResource_;
    myEngine::Material* flashMaterialData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> flashTransformResource_;
    myEngine::TransformationMatrix* flashTransformData_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE flashSrvHandleGPU_{};

public:
    /// <summary>
    /// デモモードにおける攻撃種別。
    /// </summary>
    enum class AttackMode {
        kShooting, // 射撃（ビーム）
        kMelee     // 近接（打撃・斬撃）
    };

    /// <summary>
    /// デモモードの近接突進アニメーション状態。
    /// </summary>
    enum class MeleeState {
        kIdle,
        kDash,     // 標的に向かって超高速突進
        kHit,      // 衝突した瞬間（ヒットストップなど）
        kReturn    // 元の位置に戻る
    };

private:
    AttackMode attackMode_ = AttackMode::kShooting;
    MeleeState meleeState_ = MeleeState::kIdle;
    float meleeTimer_ = 0.0f;
    myEngine::Vector3 currentFighterPos_ = { 0.0f, -3.0f, -5.0f };
    float digitalGlitchTimer_ = 0.0f;

    // ── Blender連携 (リアルタイム同期 / リプレイ録画 / パラメータ受信) ──
    static int  blenderSyncCounter_;        // game_state.json 書き出し間隔カウンタ
    bool        replayRecording_ = false;   // リプレイ録画中フラグ
    int         replayFrameCounter_ = 0;    // 録画フレーム番号
    int         replaySessionIndex_ = 0;    // リプレイセッションのインデックス
    int         blenderParamReadCounter_ = 0; // blender_params.txt 読み込み間隔カウンタ

    // ── ボス死亡演出用 ──
    bool isBossDefeatedSequence_ = false;
    float bossDefeatTimer_ = 0.0f;
    bool isDefeatBulletActive_ = false;
    myEngine::Vector3 defeatBulletPos_ = { 0.0f, 0.0f, 0.0f };
    myEngine::Vector3 defeatBulletVel_ = { 0.0f, 0.0f, 0.0f };
    float defeatBulletSize_ = 0.8f; // トドメの弾サイズ
    Microsoft::WRL::ComPtr<ID3D12Resource> defeatBulletTransformResource_;
    myEngine::TransformationMatrix* defeatBulletTransformData_ = nullptr;
    bool isBossModelVisible_ = true; // ボス自体の表示フラグ
    bool hasHitBoss_ = false; // ボスにヒットしたか
    float bossDefeatHitTimer_ = 0.0f; // ヒット後の経過時間タイマー

    /// <summary>
    /// ボス撃破時のパーツ分離・落下崩壊アニメーション用物理状態構造体。
    /// </summary>
    struct BossPartPhysics {
        myEngine::Matrix4x4 initialWorld{};
        myEngine::Vector3 initialPos = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 offset = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 rotAngle = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 angVel = { 0.0f, 0.0f, 0.0f };
        float detachTime = 0.0f;
        bool detached = false;
        bool grounded = false;
        bool impactTriggered = false;
    };
    BossPartPhysics bossBodyDebris_{};
    BossPartPhysics bossLegDebris_[8]{};
    float bossDebrisSparkTimer_ = 0.0f;
    int bossCollapseExplosionCount_ = 0;

    // 確認ループ用：ラスト一撃自動撃破デモタイマー
    float autoLastHitTimer_ = 0.0f;
    bool hasFiredAutoLastHit_ = false;

    // ── 地形(Terrain)用 ──
    std::unique_ptr<myEngine::Model> terrainModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> terrainTransformResource_;
    myEngine::TransformationMatrix* terrainTransformData_ = nullptr;
    bool hasTerrain_ = false; // 地形モデルが存在するかどうか

    // ── レール移動（曲がり道・坂対応）用 ──
    std::vector<myEngine::Vector3> waypoints_;
    std::vector<float> waypointDistances_;
    float camRelativeX_ = 0.0f;
    float camRelativeY_ = 0.0f;
    /// <summary>
    /// 進行距離からレール上の位置・進行方向・右／上方向ベクトルおよびボス座標を算出します。
    /// </summary>
    myEngine::Vector3 GetRailPosition(float progress);
    myEngine::Vector3 GetRailDirection(float progress);
    myEngine::Vector3 CalculateRailRight(const myEngine::Vector3& dir);
    myEngine::Vector3 CalculateRailUp(const myEngine::Vector3& dir, const myEngine::Vector3& right);
    myEngine::Vector3 GetBossPosition(float bodyBounce, float dropOffset = 0.0f, float yAttackOffset = 0.0f);
    bool isBossFightInitialized_ = false; // ボス戦のビルプール初期化フラグ
    bool hasStartedInitialPhase_ = false; // ロード画面の左右分割が完了して画面外へ出た後にPHASE 1を開始するフラグ

    /// <summary>
    /// コース上の曲がり角（A/Dルート分岐ポイント）の幾何情報構造体。
    /// </summary>
    struct CornerInfo {
        float cornerS = 0.0f;      // 曲がり角の中心レール距離
        float triggerS = 0.0f;     // 演出開始レール距離 (cornerS - 95m)
        int correctDir = 1;        // 正解の方向 (-1: Aキー[左], +1: Dキー[右])
        myEngine::Vector3 cornerPos = {};    // 交差点中心ワールド座標
        myEngine::Vector3 dirBefore = {};    // 進入時の進行方向ベクトル
        myEngine::Vector3 dirAfter = {};     // 脱出時の進行方向ベクトル
        myEngine::Vector3 rightBefore = {};  // 進入時の右方向ベクトル
        bool completed = false;    // 通過済みフラグ
    };
    enum class CornerTurnState {
        kNone,
        kPromptAndHold,  // 角の手前で減速し、周りを薄く赤くして A / D 長押しでルートを選ぶ（長押し中は集中線）
        kTurningCorrect, // 正しいルートを選択完了！集中線を出しながら高速バンク旋回で角を曲がる
        kTurningWrong    // 間違えたルートを選択（または時間切れ）！別方向へ進みながら徐々に画面を暗くしてGAMEOVERへ
    };
    std::vector<CornerInfo> corners_;
    CornerTurnState cornerState_ = CornerTurnState::kNone;
    int activeCornerIndex_ = -1;
    int cornerHoldingDir_ = 0;            // 現在長押し中の方向 (-1: A, +1: D, 0: なし)
    int cornerChosenDir_ = 0;             // 確定した選択方向 (-1: A, +1: D, 0: 未選択直進)
    float cornerHoldProgress_ = 0.0f;     // 長押しゲージ進捗 (0.0 ～ 1.0)
    float cornerTimer_ = 0.0f;            // 状態内タイマー
    float wrongRouteDarkenAlpha_ = 0.0f;  // 間違えたルート選択時の暗転アルファ (0.0 ～ 1.0)
    myEngine::Vector3 wrongRouteStartPos_ = {};
    myEngine::Vector3 wrongRouteMoveDir_ = {};
    std::unique_ptr<myEngine::Sprite> cornerUiSprites_[48];
    std::unique_ptr<myEngine::Sprite> cornerSpeedLineSprites_[24];
    std::unique_ptr<myEngine::Sprite> cornerPadStickBase_[2]; // 曲がり角UI用：コントローラー時のスティック土台（左・右）
    std::unique_ptr<myEngine::Sprite> cornerPadStickCap_[2];  // 曲がり角UI用：コントローラー時のLスティックキャップ（左・右）
    bool isOpeningIntro_ = true;          // ゲーム開始時の地球→ボス演出か、ボス戦突入時の再咆哮かを区別

    // ── ゲーム開始演出（地球 -> 日本 -> 東京の夜景 -> ステージ俯瞰 -> ボス登場演出）用 3Dモデル ──
    static constexpr float kBossIntroTotalDuration = 17.6f;
    std::unique_ptr<myEngine::Model> earthModel_;
    std::unique_ptr<myEngine::Model> japanModel_;
    std::unique_ptr<myEngine::Model> tokyoModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> earthTransformResource_;
    myEngine::TransformationMatrix* earthTransformData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> japanTransformResource_;
    myEngine::TransformationMatrix* japanTransformData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> tokyoTransformResource_;
    myEngine::TransformationMatrix* tokyoTransformData_ = nullptr;
    float earthAlpha_ = 0.0f;
    float japanAlpha_ = 0.0f;
    float tokyoAlpha_ = 0.0f;

    // ── ロックオンモード（戦闘機コックピット視点＆マルチロックオン一斉撃破）用 ──
    static constexpr float kLockOnMaxDuration = 5.0f;       // ロックオンモード最大持続時間（5秒）
    static constexpr float kLockOnCooldownDuration = 15.0f; // 終了後のクールタイム（15秒）
    static constexpr int   kMaxLockOnTargets = 16;          // 最大同時ロック数
    static constexpr int   kNumBossLockOnNodes = 5;         // ボス戦時にランダム出現する繋げる弱点箇所数

    /// <summary>
    /// ロックオン対象1件分の情報（雑魚敵またはボス弱点ノード）を保持する構造体。
    /// </summary>
    struct LockOnTarget {
        bool isBoss = false;
        int enemyIndex = -1;
        int bossNodeIndex = -1;                    // ボス上のどのランダム弱点ノードか (0～4)
        myEngine::Vector3 bossOffset = { 0.0f, 0.0f, 0.0f }; // ボス上のロック位置オフセット
        float lockAnimTimer = 0.0f;
    };

    /// <summary>
    /// ボス戦時にボス本体上へ配置されるロックオン弱点ノード構造体。
    /// </summary>
    struct BossLockOnNode {
        myEngine::Vector3 localOffset = { 0.0f, 0.0f, 0.0f }; // ボス中心からのオフセット (Right, Up, Forward成分)
        bool isLocked = false;
        float pulsePhase = 0.0f;
    };
    BossLockOnNode bossLockOnNodes_[kNumBossLockOnNodes]{};
    bool hasBossLockOnNodes_ = false;
    std::unique_ptr<myEngine::Sprite> bossNodeHintSprites_[kNumBossLockOnNodes]; // 未ロック弱点ノードの表示マーカー

    bool isLockOnMode_ = false;
    bool isLockOnDragging_ = false;            // ロックオンモード中に左クリック長押しで敵を繋いでいるか
    float lockOnTimer_ = 0.0f;                 // ロックオン経過時間 (0.0 ～ 5.0秒)
    float lockOnCooldownTimer_ = 0.0f;         // クールタイム残り時間 (15.0 ～ 0.0秒)
    float lockOnCockpitBlend_ = 0.0f;          // コックピット視点カメラ補間率 (0.0=通常, 1.0=戦闘機視点)
    std::vector<LockOnTarget> lockOnTargets_;  // 繋げたロックオン対象リスト
    float lockOnBossReLockTimer_ = 0.0f;       // ボス連続ロック間隔タイマー
    myEngine::Vector2 lockOnCursorScreenPos_ = { 0.0f, 0.0f }; // 最後に計算したマウスカーソルのスプライト座標系位置

    // コンボ演出・連鎖爆破（チェインフィニッシュ）用
    float lockOnComboPopTimer_ = 1.0f;         // ロック追加時のバウンド＆残像タイマー
    float lockOnComboFinishTimer_ = 0.0f;      // 一斉撃破後のコンボ余韻表示タイマー (0より大きい間表示)
    int   lockOnComboFinishCount_ = 0;         // フィニッシュ時の最終コンボ数
    /// <summary>
    /// ロックオン解除時に順次爆破させる連鎖撃破キュー1件分の構造体。
    /// </summary>
    struct LockOnBarrageItem {
        bool isBoss = false;
        int enemyIndex = -1;
        myEngine::Vector3 bossOffset = { 0.0f, 0.0f, 0.0f };
        myEngine::Vector3 prevWorldPos = { 0.0f, 0.0f, 0.0f };
        bool hasPrevPos = false;
        float delayTimer = 0.0f;
        int chainOrder = 0;
        float bossDamage = 25.0f;
    };
    std::vector<LockOnBarrageItem> lockOnBarrageQueue_; // 0.055秒間隔で連鎖爆破させるキュー

    // ロックオンHUD・コックピット枠・接続ライン・マーカー・コンボ数字描画用スプライト
    std::unique_ptr<myEngine::Sprite> lockOnHudSprites_[48];
    std::unique_ptr<myEngine::Sprite> lockOnMarkerSprites_[kMaxLockOnTargets];
    std::unique_ptr<myEngine::Sprite> lockOnInnerDiamondSprites_[kMaxLockOnTargets]; // 内側逆回転ひし形ロック枠
    std::unique_ptr<myEngine::Sprite> lockOnBracketSprites_[kMaxLockOnTargets][4];   // 四隅から挟み込むロックオン爪
    std::unique_ptr<myEngine::Sprite> lockOnRippleSprites_[kMaxLockOnTargets];       // ロック瞬間の衝撃波リング
    std::unique_ptr<myEngine::Sprite> lockOnOrderNumSprites_[kMaxLockOnTargets][2];  // 各敵横の順番数字 (10の位, 1の位)
    std::unique_ptr<myEngine::Sprite> lockOnLineSprites_[kMaxLockOnTargets + 1];     // 接続ライン（内側コア）
    std::unique_ptr<myEngine::Sprite> lockOnLineGlowSprites_[kMaxLockOnTargets + 1]; // 接続ライン（外側ネオングロー）
    std::unique_ptr<myEngine::Sprite> lockOnPulseSprites_[kMaxLockOnTargets];        // ライン上を駆け抜ける光球パルス
    std::unique_ptr<myEngine::Sprite> lockOnComboDigitSprites_[2];                   // 大コンボ数字 (10の位, 1の位)
    std::unique_ptr<myEngine::Sprite> lockOnComboGhostSprites_[2];                   // 大コンボ数字の残像ゴースト

    // ── 画面右端のプレイヤー操作ガイドUI用 ──
    float controlUiTime_ = 0.0f;
    myEngine::Vector2 prevMousePosForUi_ = { 0.0f, 0.0f };
    myEngine::Vector2 controlUiMouseOffset_ = { 0.0f, 0.0f };
    float controlUiClickAnim_ = 1.0f;
    // エイム用仮想カーソル座標（マウス移動・右スティック両対応）
    myEngine::Vector2 aimCursorPos_ = { 640.0f, 360.0f };
    myEngine::Vector2 prevRawMousePos_ = { 0.0f, 0.0f };
    bool isAimCursorInitialized_ = false;
    std::unique_ptr<myEngine::Sprite> controlUiPanelBg_;
    std::unique_ptr<myEngine::Sprite> controlUiPanelBorders_[4];
    std::unique_ptr<myEngine::Sprite> controlUiDividers_[4];
    std::unique_ptr<myEngine::Sprite> controlUiKeyW_;
    std::unique_ptr<myEngine::Sprite> controlUiKeyA_;
    std::unique_ptr<myEngine::Sprite> controlUiKeyS_;
    std::unique_ptr<myEngine::Sprite> controlUiKeyD_;
    std::unique_ptr<myEngine::Sprite> controlUiLabelMove_;
    std::unique_ptr<myEngine::Sprite> controlUiAimMouse_;
    std::unique_ptr<myEngine::Sprite> controlUiAimArrows_;
    std::unique_ptr<myEngine::Sprite> controlUiLabelAim_;
    std::unique_ptr<myEngine::Sprite> controlUiShotMouse_;
    std::unique_ptr<myEngine::Sprite> controlUiShotLClick_;
    std::unique_ptr<myEngine::Sprite> controlUiShotRipple_;
    std::unique_ptr<myEngine::Sprite> controlUiLabelShot_;
    std::unique_ptr<myEngine::Sprite> controlUiKeyQ_;
    std::unique_ptr<myEngine::Sprite> controlUiLabelLockOn_;
    std::unique_ptr<myEngine::Sprite> controlUiKeyShift_;
    std::unique_ptr<myEngine::Sprite> controlUiLabelBoost_;
    // コントローラー接続時の操作ガイドUIスプライト
    std::unique_ptr<myEngine::Sprite> controlUiPadStickBaseL_;
    std::unique_ptr<myEngine::Sprite> controlUiPadStickL_;
    std::unique_ptr<myEngine::Sprite> controlUiPadStickArrowsL_;
    std::unique_ptr<myEngine::Sprite> controlUiPadStickBaseR_;
    std::unique_ptr<myEngine::Sprite> controlUiPadStickR_;
    std::unique_ptr<myEngine::Sprite> controlUiPadRt_;
    std::unique_ptr<myEngine::Sprite> controlUiPadLb_;
    std::unique_ptr<myEngine::Sprite> controlUiPadLt_;
    std::unique_ptr<myEngine::Sprite> lockOnCtLabelSprite_;
    std::unique_ptr<myEngine::Sprite> lockOnReadyLabelSprite_;
    std::unique_ptr<myEngine::Sprite> lockOnCtDigitSprites_[2];
    std::unique_ptr<myEngine::Sprite> aimReticle2DSprite_; // ボスや敵に隠れない最前面2D照準レティクル
    std::unique_ptr<myEngine::Sprite> aimReticleRingSprite_;   // 重なり強調リング
    std::unique_ptr<myEngine::Sprite> aimReticleShadowSprite_; // (未使用)
    std::unique_ptr<myEngine::Sprite> aimReticleOutlineSprites_[8]; // 黒縁用(同一スプライトは重ね描きで色が共有されるため別個に用意)
    std::unique_ptr<myEngine::Sprite> aimReticleBoldSprites_[4];    // 緑線を太らせる用
    bool  aimLockTargetValid_ = false;    // 重なっている対象の画面位置が有効か
    myEngine::Vector2 aimLockTargetPos_ = { 0.0f, 0.0f }; // 対象の中心(スプライト座標系)
    float aimLockTargetSize_ = 100.0f;    // 囲み枠の直径(px)
    bool  aimReticleWasOnEnemy_ = false;  // 前フレームで敵に重なっていたか
    float aimReticleHitPop_ = 0.0f;       // 重なった瞬間 1.0 → 0.0 へ減衰(拡大演出)
    float aimReticleAnimTime_ = 0.0f;     // 重なり中のリング脈動用

    // ── プレイヤー死亡演出＆テレビ砂嵐トランジション用（通常戦・ボス戦共通） ──
    bool isPlayerDeathSequence_ = false;
    float playerDeathTimer_ = 0.0f;
    myEngine::Vector3 playerDeathPos_ = { 0.0f, 0.0f, 0.0f };
    myEngine::Vector3 playerDeathVel_ = { 0.0f, 0.0f, 0.0f };
    myEngine::Vector3 playerDeathRot_ = { 0.0f, 0.0f, 0.0f };
    bool hasPlayerDeathBigExplosion_ = false;
    static constexpr float kPlayerDeathCrashDuration = 1.9f;  // 墜落・爆散演出時間
    static constexpr float kPlayerDeathStaticDuration = 1.6f; // 徐々に砂嵐が強まって画面を覆う時間

    /// <summary>
    /// ロックオンした敵を一斉撃破してロックオンモードを終了し、クールタイムを開始します。
    /// </summary>
    void ExecuteLockOnBarrage(const myEngine::Vector3& fighterWorldPos, const myEngine::Vector3& playerRailRight, const myEngine::Vector3& playerRailUp);
    /// <summary>
    /// 連鎖爆破キューを毎フレーム更新し、順次ターゲットを撃破します。
    /// </summary>
    void UpdateLockOnBarrageQueue(float deltaTime, const myEngine::Vector3& fighterWorldPos, const myEngine::Vector3& playerRailRight, const myEngine::Vector3& playerRailUp);
};
