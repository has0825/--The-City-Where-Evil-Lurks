#pragma once
#include <memory>
#include <array>
#include <vector>
#include <string>
#include <wrl.h>
#include <d3d12.h>
#include "Sprite.h"
#include "Model.h"
#include "MathUtil.h"
#include "DataTypes.h"

/// <summary>
/// シーン遷移時の斬撃・ガラス破砕・ロード進捗演出を管理するシングルトンクラス。
/// </summary>
class LoadingScreen {
public:
    /// <summary>
    /// ロード完了後の遷移演出パターン。
    /// </summary>
    enum class ExitPattern {
        kReverseSlashSplitLeftRight, // パターン0: 右斜め下 -> 左斜め上へ1回斬って左右に開く
        kMultiSlashGlassShatter      // パターン1: 色んな方向から何度も斬りつけ、正面から突っ込んでガラスを割り、ゲーム内プレイヤーと重なって始まる
    };

    /// <summary>
    /// ロード遷移演出の進行フェーズ。
    /// </summary>
    enum class TransitionPhase {
        kSlashTitle,             // 1. 左斜め上 -> 右斜め下へプレイヤー機が横断してタイトル画面を切る
        kSplitTitleUpDown,       // 2. 切れたタイトル画面が上下に移動し、隙間からロード画面が出る
        kLoadingProgress,        // 3. ロード画面表示＆ゲージ進行（裏で次シーン生成・初期化）
        kSlashLoadingReverse,    // [パターン0] 4A. 右斜め下 -> 左斜め上へプレイヤー機が逆横断してロード画面を切る
        kSplitLoadingLeftRight,  // [パターン0] 5A. 切れたロード画面が左右に移動し、隙間からゲーム画面が出る
        kMultiSlashLoading,      // [パターン1] 4B. 色んな方向から何度も横断して切れ目を入れた後、正面から突っ込む
        kGlassShatterAndOverlap, // [パターン1] 5B. ガラスが割れて破片が飛び散り、突っ込んだ機体がゲーム内プレイヤーと重なる
        kCompleted               // 6. 完全に画面外へ出たら完了（直後にPHASE 1開始）
    };

    /// <summary>make_uniqueからコンストラクタを安全に呼び出すためのパスキー。</summary>
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class LoadingScreen;
    };

    /// <summary>Passkey Idiom 用の公開コンストラクタ（クラス内部からのみ生成可能）。</summary>
    explicit LoadingScreen(ConstructorKey) {}

    /// <summary>
    /// シングルトンインスタンスを取得します。
    /// </summary>
    static LoadingScreen* GetInstance();

    /// <summary>
    /// ロード画面の初期化・リセット・更新・描画を行います。
    /// </summary>
    void Initialize();
    void Reset();
    void Update(float dt, float progress);
    void Draw();

    /// <summary>
    /// ロード完了後の遷移演出パターンを設定・取得します。
    /// </summary>
    void SetExitPattern(ExitPattern pattern) { exitPattern_ = pattern; }
    ExitPattern GetExitPattern() const { return exitPattern_; }

    /// <summary>
    /// ロード進捗および現在フェーズを設定・取得します。
    /// </summary>
    void SetProgress(float progress) { targetProgress_ = progress; }
    float GetProgress() const { return currentProgress_; }
    TransitionPhase GetPhase() const { return phase_; }

    /// <summary>
    /// 次シーン読み込み可否・下層描画可否・機体非表示・完了状態を取得します。
    /// </summary>
    bool IsReadyToLoadNextScene() const {
        return phase_ == TransitionPhase::kLoadingProgress ||
               phase_ == TransitionPhase::kSlashLoadingReverse ||
               phase_ == TransitionPhase::kSplitLoadingLeftRight ||
               phase_ == TransitionPhase::kMultiSlashLoading ||
               phase_ == TransitionPhase::kGlassShatterAndOverlap ||
               phase_ == TransitionPhase::kCompleted;
    }
    bool ShouldDrawNextSceneUnderneath() const {
        return phase_ == TransitionPhase::kSplitLoadingLeftRight ||
               phase_ == TransitionPhase::kGlassShatterAndOverlap;
    }
    bool ShouldHideInGamePlayer() const;
    bool IsTransitionCompleted() const { return isTransitionCompleted_; }

private:
    friend struct std::default_delete<LoadingScreen>;
    ~LoadingScreen() = default;
    LoadingScreen(const LoadingScreen&) = delete;
    LoadingScreen& operator=(const LoadingScreen&) = delete;

    static std::unique_ptr<LoadingScreen> sInstance_;

    /// <summary>
    /// ガラス破砕片メッシュを構築します。
    /// </summary>
    void BuildGlassShards();
    /// <summary>
    /// 現在のバックバッファを遷移用テクスチャへキャプチャします。
    /// </summary>
    void CaptureCurrentBackBuffer(ID3D12GraphicsCommandList* commandList);
    /// <summary>
    /// ロード画面の背景・ゲージ・文字ベースを描画します。
    /// </summary>
    void DrawLoadingBase(ID3D12GraphicsCommandList* commandList, const myEngine::Matrix4x4& orthoProjection, myEngine::Vector2 shakeOffset = { 0.0f, 0.0f });
    /// <summary>
    /// 2点間を結ぶ線分スプライトを描画します。
    /// </summary>
    void DrawLineSprite(
        myEngine::Sprite* sprite,
        ID3D12GraphicsCommandList* commandList,
        const myEngine::Matrix4x4& orthoProjection,
        float x0, float y0, float x1, float y1,
        float thickness, const myEngine::Vector4& color);
    /// <summary>
    /// 画面を横断する斬撃演出用3D戦闘機を描画します。
    /// </summary>
    void DrawSlashFighter3D(
        ID3D12GraphicsCommandList* commandList,
        float screenX, float screenY,
        float dirScreenX, float dirScreenY,
        float progress01);
    /// <summary>
    /// 正面突入からゲーム内機体へ重なる3D戦闘機を描画します。
    /// </summary>
    void DrawDiveAndOverlapFighter3D(
        ID3D12GraphicsCommandList* commandList,
        float diveProgress01,
        bool isShatterPhase,
        float shatterProgress01);
    /// <summary>
    /// 動的頂点バッファを用いた2Dメッシュバッチを描画します。
    /// </summary>
    void DrawDynamicBatch(
        ID3D12GraphicsCommandList* commandList,
        const myEngine::Matrix4x4& orthoProjection,
        const std::vector<myEngine::VertexData>& vertices,
        myEngine::VertexData* mappedVertices,
        const D3D12_VERTEX_BUFFER_VIEW& vbView,
        ID3D12Resource* matRes,
        myEngine::Material* matData,
        ID3D12Resource* wvpRes,
        myEngine::TransformationMatrix* wvpData,
        D3D12_GPU_DESCRIPTOR_HANDLE srvHandle,
        const myEngine::Vector4& color);

private:
    /// <summary>
    /// 斬撃演出用3Dカメラの定数バッファ構造体。
    /// </summary>
    struct SlashCameraCB {
        myEngine::Vector3 worldPosition;
        float padding;
    };

    /// <summary>
    /// ガラス破砕演出の三角形破片1枚分のデータ構造体。
    /// </summary>
    struct GlassShard {
        myEngine::Vector2 basePos[3];
        myEngine::Vector2 uv[3];
        myEngine::Vector2 center;
        myEngine::Vector2 vel;
        float rotXSpeed = 0.0f;
        float rotYSpeed = 0.0f;
        float rotZSpeed = 0.0f;
        float scaleSpeed = 0.0f;
        float delay = 0.0f;
    };

    std::unique_ptr<myEngine::Sprite> background_;
    std::unique_ptr<myEngine::Sprite> textBg_;
    std::unique_ptr<myEngine::Sprite> textFill_;
    std::array<std::unique_ptr<myEngine::Sprite>, 6> dots_;

    // 画面キャプチャ＆分割描画用リソース
    Microsoft::WRL::ComPtr<ID3D12Resource> capturedTextureResource_;
    uint32_t capturedSrvIndex_ = 0;
    D3D12_GPU_DESCRIPTOR_HANDLE capturedSrvHandleGPU_{};
    std::unique_ptr<myEngine::Sprite> capturedFullSprite_;
    std::unique_ptr<myEngine::Sprite> capturedUpperRightSprite_;
    std::unique_ptr<myEngine::Sprite> capturedLowerLeftSprite_;

    // 斬撃ライン・切断面エッジ発光用スプライト
    std::unique_ptr<myEngine::Sprite> slashGlowOuterSprite_;
    std::unique_ptr<myEngine::Sprite> slashGlowMidSprite_;
    std::unique_ptr<myEngine::Sprite> slashCoreSprite_;
    std::unique_ptr<myEngine::Sprite> slashEdgeSpriteA_;
    std::unique_ptr<myEngine::Sprite> slashEdgeSpriteB_;
    std::unique_ptr<myEngine::Sprite> slashEdgeCoreA_;
    std::unique_ptr<myEngine::Sprite> slashEdgeCoreB_;
    std::unique_ptr<myEngine::Sprite> slashFlashSprite_;

    // 複数回の斬撃ライン＆ガラスひび割れ一括描画用ダイナミックバッチ
    static constexpr uint32_t kMaxBatchVertices = 2400;
    Microsoft::WRL::ComPtr<ID3D12Resource> slashGlowBatchVbRes_;
    myEngine::VertexData* slashGlowBatchMapped_ = nullptr;
    D3D12_VERTEX_BUFFER_VIEW slashGlowBatchVbView_{};
    Microsoft::WRL::ComPtr<ID3D12Resource> slashGlowBatchMatRes_;
    myEngine::Material* slashGlowBatchMatData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> slashGlowBatchWvpRes_;
    myEngine::TransformationMatrix* slashGlowBatchWvpData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> slashCoreBatchVbRes_;
    myEngine::VertexData* slashCoreBatchMapped_ = nullptr;
    D3D12_VERTEX_BUFFER_VIEW slashCoreBatchVbView_{};
    Microsoft::WRL::ComPtr<ID3D12Resource> slashCoreBatchMatRes_;
    myEngine::Material* slashCoreBatchMatData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> slashCoreBatchWvpRes_;
    myEngine::TransformationMatrix* slashCoreBatchWvpData_ = nullptr;

    // ガラス破片（112枚のポリゴン破片）描画用ダイナミックバッチ
    std::vector<GlassShard> glassShards_;
    static constexpr uint32_t kMaxShardVertices = 600;
    Microsoft::WRL::ComPtr<ID3D12Resource> shatterTexVbRes_;
    myEngine::VertexData* shatterTexMapped_ = nullptr;
    D3D12_VERTEX_BUFFER_VIEW shatterTexVbView_{};
    Microsoft::WRL::ComPtr<ID3D12Resource> shatterTexMatRes_;
    myEngine::Material* shatterTexMatData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> shatterTexWvpRes_;
    myEngine::TransformationMatrix* shatterTexWvpData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> shatterGlintVbRes_;
    myEngine::VertexData* shatterGlintMapped_ = nullptr;
    D3D12_VERTEX_BUFFER_VIEW shatterGlintVbView_{};
    Microsoft::WRL::ComPtr<ID3D12Resource> shatterGlintMatRes_;
    myEngine::Material* shatterGlintMatData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> shatterGlintWvpRes_;
    myEngine::TransformationMatrix* shatterGlintWvpData_ = nullptr;

    // 画面を横断・突入して斬る3Dプレイヤー機モデル
    std::unique_ptr<myEngine::Model> slashFighterModel_;
    Microsoft::WRL::ComPtr<ID3D12Resource> slashFighterTransformRes_;
    myEngine::TransformationMatrix* slashFighterTransformData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> slashFighterLightRes_;
    myEngine::DirectionalLight* slashFighterLightData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> slashFighterCameraRes_;
    SlashCameraCB* slashFighterCameraData_ = nullptr;

    ExitPattern exitPattern_ = ExitPattern::kReverseSlashSplitLeftRight;
    TransitionPhase phase_ = TransitionPhase::kSlashTitle;
    float phaseTimer_ = 0.0f;
    float time_ = 0.0f;
    float currentProgress_ = 0.0f;
    float targetProgress_ = 0.0f;
    bool hasCapturedTitle_ = false;
    bool hasCapturedLoading_ = false;
    bool hasCapturedCrackedLoading_ = false;
    bool isTransitionCompleted_ = false;
    bool isInitialized_ = false;
};


