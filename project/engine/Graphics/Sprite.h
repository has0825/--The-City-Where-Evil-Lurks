#pragma once
#include <string>
#include <memory> // ★追加
#include <wrl.h>
#include <d3d12.h>

// 必要なヘッダーをインクルード
#include "D3D12Util.h"
#include "MathTypes.h"
#include "DataTypes.h"
#include "TextureManager.h"

namespace myEngine {

/// <summary>
/// テクスチャ付き2D矩形スプライトの生成・トランスフォーム管理・描画を行うクラス。
/// </summary>
class Sprite {
public:
    /// <summary>
    /// スプライトを生成・初期化して返します。
    /// </summary>
    /// <param name="textureName">TextureManager に登録済みのテクスチャ名</param>
    /// <param name="position">初期座標</param>
    static std::unique_ptr<Sprite> Create(const std::string& textureName, Vector2 position);

    /// <summary>
    /// 頂点・マテリアル・WVP用バッファを生成して初期化します。
    /// </summary>
    void Initialize(const std::string& textureName, Vector2 position);

    /// <summary>
    /// 毎フレームの更新処理を行います。
    /// </summary>
    void Update();

    /// <summary>
    /// 登録テクスチャ、または任意のSRVハンドルを使用してスプライトを描画します。
    /// </summary>
    void Draw(ID3D12GraphicsCommandList* commandList, const Matrix4x4& viewProjection);
    void DrawCustomSrv(ID3D12GraphicsCommandList* commandList, const Matrix4x4& viewProjection, D3D12_GPU_DESCRIPTOR_HANDLE customSrvHandle, UINT vertexCount = 6, UINT startVertexLocation = 0);

    /// <summary>
    /// 中央基準の座標・サイズ・Z回転・色を指定してスプライトを描画します。
    /// </summary>
    void DrawCentered(ID3D12GraphicsCommandList* commandList, const Matrix4x4& viewProjection, float cx, float cy, float width, float height, float rotZ, const Vector4& color);

    /// <summary>
    /// 押し込み＆波紋アニメーション付きのRTボタンアイコンを描画します（各シーン共通UI）。
    /// </summary>
    static void DrawAnimatedRtPrompt(
        ID3D12GraphicsCommandList* commandList,
        const Matrix4x4& viewProjection,
        Sprite* iconSprite,
        Sprite* rippleSprite,
        float cx,
        float cy,
        float animTime,
        float alpha,
        float rtValue,
        bool isRtDown,
        float iconWidth = 48.0f,
        float iconHeight = 60.0f);

    /// <summary>
    /// テクスチャの切り取り範囲（左上XY・幅・高さ）を設定します。
    /// </summary>
    void SetTextureRect(float left, float top, float width, float height);

    /// <summary>
    /// 描画色（アルファ含む）を設定します。
    /// </summary>
    void SetColor(const Vector4& color);

    /// <summary>
    /// テクスチャのメタデータ（元サイズ等）を取得します。
    /// </summary>
    const DirectX::TexMetadata& GetMetadata() const { return metadata_; }

    /// <summary>
    /// トランスフォーム（座標・回転・スケール）を取得・設定します。
    /// </summary>
    EulerTransform& GetTransform() { return transform_; }
    const EulerTransform& GetTransform() const { return transform_; }
    void SetTransform(const EulerTransform& transform) { transform_ = transform; }

private:
    EulerTransform transform_{}; // 座標、回転、スケール
    std::string textureName_;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Material* materialData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
    TransformationMatrix* wvpData_ = nullptr;

    // テクスチャの元サイズ
    DirectX::TexMetadata metadata_;
};

} // namespace myEngine
