#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include "D3D12Util.h"
#include "DataTypes.h"
#include "MathUtil.h"
#include "Camera.h"
#include "AdvancedAnimation.h"

struct aiNode;

namespace myEngine {

/// <summary>
/// モデル階層構造におけるノードのローカル行列・名前・子ノードを保持する構造体。
/// </summary>
struct Node {
    Matrix4x4 localMatrix = MakeIdentity4x4();
    std::string name;
    std::vector<Node> children;
};

/// <summary>
/// 位置・拡縮アニメーション用のキーフレーム構造体。
/// </summary>
struct AnimationKey {
    float time;
    Vector3 value;
};

/// <summary>
/// 回転（クォータニオン）アニメーション用のキーフレーム構造体。
/// </summary>
struct AnimationRotationKey {
    float time;
    Quaternion value;
};

/// <summary>
/// 対象ノードごとの位置・回転・拡縮キー列をまとめたアニメーションチャンネル構造体。
/// </summary>
struct AnimationChannel {
    std::string nodeName;
    std::vector<AnimationKey> positionKeys;
    std::vector<AnimationRotationKey> rotationKeys;
    std::vector<AnimationKey> scaleKeys;
};

/// <summary>
/// 1クリップ分のアニメーション再生時間・ティックレート・チャンネル一覧を保持する構造体。
/// </summary>
struct Animation {
    std::string name;
    float duration;
    float ticksPerSecond;
    std::vector<AnimationChannel> channels;

    Animation() : duration(0.0f), ticksPerSecond(0.0f) {}
};

const uint32_t kMaxBones = 128;

/// <summary>
/// スキニング用ボーン行列配列を格納する定数バッファ構造体。
/// </summary>
struct SkinningPalette {
    Matrix4x4 boneMatrices[kMaxBones];
};

/// <summary>
/// 複数モデルインスタンス間で共有可能な頂点・インデックス・マテリアル・GPUバッファ構造体。
/// </summary>
struct ModelCommonData {
    std::vector<VertexData> vertices;
    std::vector<uint32_t> indices;
    MaterialData materialData;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource;
    D3D12_INDEX_BUFFER_VIEW indexBufferView{};
};

/// <summary>
/// 3Dメッシュの生成・GLTF読み込み・アニメーション更新・各種描画を行うモデルクラス。
/// </summary>
class Model {
public:
    /// <summary>
    /// 各種プリミティブ形状および動的リボン・GLTFモデルを生成します。
    /// </summary>
    static std::unique_ptr<Model> CreateParticleModel(ID3D12Device* device);
    static std::unique_ptr<Model> CreateRingModel(ID3D12Device* device);
    static std::unique_ptr<Model> CreateCylinderModel(ID3D12Device* device);
    static std::unique_ptr<Model> CreateSphereModel(ID3D12Device* device);
    static std::unique_ptr<Model> CreateCocoonModel(ID3D12Device* device);
    static std::unique_ptr<Model> CreateDynamicRibbonModel(ID3D12Device* device, uint32_t maxStrands, uint32_t nodesPerStrand);
    static std::unique_ptr<Model> CreateBoxModel(ID3D12Device* device);
    static std::unique_ptr<Model> LoadGLTF(const std::string& filename, ID3D12Device* device);
    static void ClearCache();

    /// <summary>
    /// コンストラクタ／デストラクタ。
    /// </summary>
    Model() = default;
    ~Model() = default;

    /// <summary>
    /// 共有データまたはモデルデータから頂点・インデックス・マテリアルバッファを初期化します。
    /// </summary>
    void Initialize(ID3D12Device* device, ModelCommonData* commonData);
    void Initialize(const ModelData& modelData, ID3D12Device* device);

    /// <summary>
    /// 毎フレームの更新処理を行います。
    /// </summary>
    void Update();

    /// <summary>
    /// 単独描画・インスタンシング描画・環境マップ付き3Dモデル描画を行います。
    /// </summary>
    void Draw(ID3D12GraphicsCommandList* commandList);
    void Draw(
        ID3D12GraphicsCommandList* commandList,
        UINT instanceCount,
        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandle);
    void DrawModel(
        ID3D12GraphicsCommandList* commandList,
        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE environmentSrvHandle);

    /// <summary>
    /// 同形状モデルの連続描画用に頂点・インデックス・テクスチャ設定と実描画を分離して実行します。
    /// </summary>
    void PrepareDraw(
        ID3D12GraphicsCommandList* commandList,
        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE environmentSrvHandle);
    void DrawPrepared(ID3D12GraphicsCommandList* commandList);

    /// <summary>
    /// GPU スキニング用 SkinCluster を用いてモデルを描画します。
    /// </summary>
    void DrawSkinningModel(
        ID3D12GraphicsCommandList* commandList,
        const AdvAnim::SkinCluster& skinCluster,
        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE environmentSrvHandle,
        D3D12_GPU_VIRTUAL_ADDRESS transformationMatrixAddress,
        D3D12_GPU_VIRTUAL_ADDRESS directionalLightAddress,
        D3D12_GPU_VIRTUAL_ADDRESS cameraAddress);

    /// <summary>
    /// 環境マップ反射係数・マテリアル色・ライティング有効状態を設定します。
    /// </summary>
    void SetEnvironmentCoefficient(float coefficient);
    void SetColor(const Vector4& color);
    void SetLightingEnabled(bool enabled);

    /// <summary>
    /// ボーンアニメーションの時刻を進め、スキニング行列を再計算します。
    /// </summary>
    void UpdateAnimation(float deltaTime);

    /// <summary>
    /// 動的シルクリボンメッシュの頂点をカメラ向きビルボードに沿って更新します。
    /// </summary>
    void UpdateSilkRibbons(
        const Vector3* strandNodes,
        const float* strandWidths,
        const bool* strandActive,
        uint32_t strandCount,
        uint32_t nodesPerStrand,
        const Vector3& camPos);

    /// <summary>
    /// 高速描画用の各種バッファビュー・インデックス数・マテリアルリソースを取得します。
    /// </summary>
    D3D12_VERTEX_BUFFER_VIEW GetVertexBufferView() const { return commonData_ ? commonData_->vertexBufferView : vertexBufferView_; }
    D3D12_INDEX_BUFFER_VIEW GetIndexBufferView() const { return commonData_ ? commonData_->indexBufferView : indexBufferView_; }
    UINT GetIndexCount() const { return commonData_ ? (UINT)commonData_->indices.size() : (UINT)indices_.size(); }
    ID3D12Resource* GetMaterialResource() const { return materialResource_.Get(); }

    /// <summary>
    /// トランスフォーム・ボーンマップ・スキニングパレットデータへのアクセサです。
    /// </summary>
    EulerTransform& GetTransform() { return transform_; }
    const EulerTransform& GetTransform() const { return transform_; }
    void SetTransform(const EulerTransform& transform) { transform_ = transform; }
    void SetBones(const std::map<std::string, Bone>& bones) { bones_ = bones; }
    const std::map<std::string, Bone>& GetBones() const { return bones_; }
    SkinningPalette* GetSkinningData() const { return skinningData_; }

private:
    EulerTransform transform_ = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    float environmentCoefficient_ = 0.0f;
    Node rootNode_;

    // スキニング関連
    std::map<std::string, Bone> bones_;
    std::unique_ptr<Animation> animation_;
    float animationTime_ = 0.0f;
    Microsoft::WRL::ComPtr<ID3D12Resource> skinningResource_;
    SkinningPalette* skinningData_ = nullptr;

    ModelCommonData* commonData_ = nullptr;
    std::vector<VertexData> vertices_;
    std::vector<uint32_t> indices_;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    D3D12_INDEX_BUFFER_VIEW indexBufferView_{};
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    VertexData* mappedVertices_ = nullptr;
    uint32_t ribbonMaxStrands_ = 0;
    uint32_t ribbonNodesPerStrand_ = 0;

    /// <summary>
    /// Assimp のノード階層を再帰読み込みし、スキニング行列を更新します。
    /// </summary>
    void ReadNodeHierarchy(struct aiNode* node, Node& outNode);
    void ComputeSkinningMatrices(Node& node, const Matrix4x4& parentMatrix);
};

} // namespace myEngine
