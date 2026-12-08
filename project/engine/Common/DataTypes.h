#pragma once
#include "engine/Math/MathTypes.h"
#include <string>
#include <vector>
#include <map>
#include <cstdint>

namespace myEngine {

/// <summary>
/// 3Dモデル描画用の頂点データ構造体（位置・UV・法線・ジョイント影響）。
/// </summary>
struct VertexData {
	Vector4 position;
	Vector2 texcoord;
	Vector3 normal;
	uint32_t jointIndices[4];
	float jointWeights[4];
};

/// <summary>
/// スキニング計算用の頂点データ構造体。
/// </summary>
struct VertexDataSkinning {
	Vector4 position;
	Vector2 texcoord;
	Vector3 normal;
	float weight[4];
	uint32_t index[4];
};

/// <summary>
/// 1頂点が受けるジョイント影響（最大4本）の構造体。
/// </summary>
struct VertexInfluence {
	float weight[4];
	uint32_t index[4];
};

/// <summary>
/// スキニング用 ComputeShader へ渡す頂点数情報の構造体。
/// </summary>
struct SkinningInformation {
	uint32_t numVertices;
};

/// <summary>
/// ジョイントが1頂点に与えるウェイト情報の構造体。
/// </summary>
struct VertexWeightData {
	float weight;
	uint32_t vertexIndex;
};

/// <summary>
/// ジョイント単位の逆バインドポーズ行列と頂点ウェイト一覧の構造体。
/// </summary>
struct JointWeightData {
	Matrix4x4 inverseBindPoseMatrix;
	std::vector<VertexWeightData> vertexWeights;
};

/// <summary>
/// シェーダーへ転送するマテリアル定数バッファの構造体。
/// </summary>
struct Material {
	Vector4 color;
	int32_t enableLighting;
	float padding[3];
	Matrix4x4 uvTransform;
	float shininess;
	float environmentCoefficient;
	float padding2[2];
};

/// <summary>
/// アプリ側で管理するマテリアル情報（テクスチャパス）の構造体。
/// </summary>
struct MaterialData {
	std::string textureFilePath;
};

/// <summary>
/// スケルタルアニメーション用ボーン情報の構造体。
/// </summary>
struct Bone {
	std::string name;
	uint32_t index;
	Matrix4x4 offsetMatrix;

	Bone() : index(0), offsetMatrix({}) {}
};

/// <summary>
/// 読み込んだモデルの頂点・インデックス・マテリアル・スキンクラスタ情報の構造体。
/// </summary>
struct ModelData {
	std::vector<VertexData> vertices;
	std::vector<uint32_t> indices;
	MaterialData material;
	std::map<std::string, JointWeightData> skinClusterData;
};

/// <summary>
/// シェーダーの TransformationMatrix に対応する座標変換定数バッファの構造体。
/// </summary>
struct TransformationMatrix {
	Matrix4x4 WVP;
	Matrix4x4 World;
	Vector4 color; // モデル単位のカラー(アルファフェード等に使用)
};

/// <summary>
/// 平行光源・スポットライト・夜間街灯／エミッシブ設定をまとめたライト定数バッファの構造体。
/// </summary>
struct DirectionalLight {
	Vector4 color;
	Vector3 direction;
	float intensity;

	// スポットライト拡張用
	int enableSpotLight;
	Vector3 spotLightPos;
	float spotLightRange;
	Vector3 spotLightDir;
	float spotLightCosAngle;
	Vector3 spotLightColor;
	float spotLightIntensity;
	float padding[3];

	// 夜ステージ用：街灯ポイントライト＆窓・電球エミッシブ
	uint32_t enableNightEmissive; // 0: 無効, 1: ビル窓明かり, 2: 街灯電球, 3: ボス目発光
	float streetLampIntensity;
	float streetLampRange;
	uint32_t numStreetLamps;
	Vector4 streetLampPositions[16]; // xyz: 電球ワールド座標, w: 未使用
	Vector3 streetLampColor;
	float emissiveIntensity;
};

/// <summary>
/// シェーダーへ転送するカメラワールド座標の定数バッファ構造体。
/// </summary>
struct CameraData {
	Vector3 worldPosition;
};

} // namespace myEngine
