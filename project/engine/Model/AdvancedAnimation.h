#pragma once

#include "MathUtil.h"
#include "DataTypes.h"
#include <string>
#include <vector>
#include <map>
#include <span>
#include <array>
#include <d3d12.h>
#include <wrl.h>
#include <optional>

namespace myEngine {

namespace AdvAnim {

    /// <summary>
    /// モデル階層構造における1ノード分のトランスフォーム・子ノード情報構造体。
    /// </summary>
    struct Node {
        QuaternionTransform transform;
        Matrix4x4 localMatrix;
        std::string name;
        std::vector<Node> children;
    };

    /// <summary>
    /// スケルトンを構成するジョイント（ボーン関節）の階層・姿勢データ構造体。
    /// </summary>
    struct Joint {
        QuaternionTransform transform;
        Matrix4x4 localMatrix;
        Matrix4x4 skeletonSpaceMatrix;
        std::string name;
        std::vector<int32_t> children;
        int32_t index;
        std::optional<int32_t> parent;
    };

    /// <summary>
    /// ジョイント配列と名前引きマップを保持するスケルトン構造体。
    /// </summary>
    struct Skeleton {
        int32_t root;
        std::map<std::string, int32_t> jointMap;
        std::vector<Joint> joints;
    };

    const uint32_t kNumMaxInfluence = 4;

    /// <summary>
    /// 1頂点あたりのボーン影響ウェイトとジョイントインデックス配列の構造体。
    /// </summary>
    struct VertexInfluence {
        std::array<float, kNumMaxInfluence> weights;
        std::array<int32_t, kNumMaxInfluence> jointIndices;
    };

    /// <summary>
    /// GPU スキニングシェーダへ転送する行列パレット1ジョイント分の構造体。
    /// </summary>
    struct WellForGPU {
        Matrix4x4 skeletonSpaceMatrix;
        Matrix4x4 skeletonSpaceInverseTransposeMatrix;
    };

    /// <summary>
    /// ComputeShader スキニングに渡す頂点数情報の構造体。
    /// </summary>
    struct SkinningInformation {
        uint32_t numVertices;
    };

    /// <summary>
    /// スキニング用バッファ群（Influence / Palette / 入出力頂点 / SRV・UAV）をまとめた構造体。
    /// </summary>
    struct SkinCluster {
        std::vector<Matrix4x4> inverseBindPoseMatrices;
        Microsoft::WRL::ComPtr<ID3D12Resource> influenceResource;
        D3D12_VERTEX_BUFFER_VIEW influenceBufferView;
        std::pair<D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE> influenceSrvHandle;
        std::span<VertexInfluence> mappedInfluence;
        Microsoft::WRL::ComPtr<ID3D12Resource> paletteResource;
        std::span<WellForGPU> mappedPalette;
        std::pair<D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE> paletteSrvHandle;

        // CS用
        Microsoft::WRL::ComPtr<ID3D12Resource> inputVertexResource;
        std::pair<D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE> inputVertexSrvHandle;

        Microsoft::WRL::ComPtr<ID3D12Resource> outputVertexResource;
        D3D12_VERTEX_BUFFER_VIEW outputVertexBufferView;
        std::pair<D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE> outputVertexUavHandle;

        Microsoft::WRL::ComPtr<ID3D12Resource> infoResource;
        SkinningInformation* mappedInfo = nullptr;

        uint32_t paletteSrvIndex;
        uint32_t inputVertexSrvIndex;
        uint32_t influenceSrvIndex;
        uint32_t outputVertexUavIndex;
    };

    /// <summary>
    /// 読み込んだアニメーション対応モデルのメッシュ・ノード・ボーン情報構造体。
    /// </summary>
    struct AnimatedModel {
        ModelData modelData;
        Node rootNode;
        std::map<std::string, Bone> bones;
    };

    /// <summary>
    /// 時刻と値のペアで構成されるキーフレームテンプレート構造体。
    /// </summary>
    template <typename tValue>
    struct Keyframe {
        float time;
        tValue value;
    };
    using KeyframeVector3 = Keyframe<Vector3>;
    using KeyframeQuaternion = Keyframe<Quaternion>;

    /// <summary>
    /// キーフレーム列を保持するアニメーションカーブテンプレート構造体。
    /// </summary>
    template<typename tValue>
    struct AnimationCurve {
        std::vector<Keyframe<tValue>> keyframes;
    };

    /// <summary>
    /// 1ノードに対する平行移動・回転・拡縮のアニメーションカーブ構造体。
    /// </summary>
    struct NodeAnimation {
        AnimationCurve<Vector3> translate;
        AnimationCurve<Quaternion> rotate;
        AnimationCurve<Vector3> scale;
    };

    /// <summary>
    /// アニメーション全体の再生時間とノード別カーブ群を保持する構造体。
    /// </summary>
    struct Animation {
        float duration; // アニメーション全体の尺（単位は秒）
        std::map<std::string, NodeAnimation> nodeAnimations;
    };

    /// <summary>
    /// 指定パスからアニメーション対応モデルファイル／アニメーションファイルを読み込みます。
    /// </summary>
    AnimatedModel LoadModelFile(const std::string& directoryPath, const std::string& filename);
    Animation LoadAnimationFile(const std::string& directoryPath, const std::string& filename);

    /// <summary>
    /// ルートノードからスケルトンを構築し、アニメーション適用および姿勢行列の更新を行います。
    /// </summary>
    Skeleton CreateSkeleton(const Node& rootNode);
    void ApplyAnimation(Skeleton& skeleton, const Animation& animation, float animationTime);
    void Update(Skeleton& skeleton);

    /// <summary>
    /// スケルトンとモデルデータから GPU スキニング用の SkinCluster を生成します。
    /// </summary>
    SkinCluster CreateSkinCluster(
        ID3D12Device* device,
        const Skeleton& skeleton,
        const ModelData& modelData,
        ID3D12DescriptorHeap* descriptorHeap,
        uint32_t descriptorSize);

    /// <summary>
    /// スケルトンの最新姿勢行列を SkinCluster のパレットバッファへ転送します。
    /// </summary>
    void Update(SkinCluster& skinCluster, const Skeleton& skeleton);

    /// <summary>
    /// 指定時刻におけるキーフレーム列の補間値（Vector3 / Quaternion）を算出します。
    /// </summary>
    Vector3 CalculateValue(const std::vector<KeyframeVector3>& keyframes, float time);
    Quaternion CalculateValue(const std::vector<KeyframeQuaternion>& keyframes, float time);

} // namespace AdvAnim

} // namespace myEngine
