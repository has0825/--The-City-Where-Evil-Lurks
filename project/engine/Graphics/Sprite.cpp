#include "Sprite.h"
#include "MathUtil.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include "DirectXCommon.h"

namespace myEngine {

// ★ rawポインタから unique_ptr を返す形に変更
std::unique_ptr<Sprite> Sprite::Create(const std::string& textureName, Vector2 position) {
    std::unique_ptr<Sprite> sprite = std::make_unique<Sprite>();
    sprite->Initialize(textureName, position);
    return sprite;
}

void Sprite::Initialize(const std::string& textureName, Vector2 position) {
    textureName_ = textureName;
    TextureManager* texManager = TextureManager::GetInstance();

    // テクスチャがロードされていなければロード（一括管理）
    texManager->LoadTexture(textureName);
    metadata_ = texManager->GetMetaData(textureName);

    // デバイス取得
    ID3D12Device* device = DirectXCommon::GetInstance()->GetDevice();

    // ★ サイズを 1.0f x 1.0f に固定する (大きさは Transform.scale で制御するため)
    VertexData vertices[] = {
        // pos(x,y,z,w), tex(u,v), normal(x,y,z)
        // 1枚目の三角形
        {{0.0f, 1.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, -1.0f}}, // 左下
        {{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}}, // 左上
        {{1.0f, 1.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, -1.0f}}, // 右下

        // 2枚目の三角形
        {{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}}, // 左上
        {{1.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f, -1.0f}}, // 右上
        {{1.0f, 1.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, -1.0f}}, // 右下
    };

    // 頂点バッファ生成
    vertexResource_ = CreateBufferResource(device, sizeof(vertices));
    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    vertexBufferView_.SizeInBytes = sizeof(vertices);
    vertexBufferView_.StrideInBytes = sizeof(VertexData);

    // 頂点データを転送
    VertexData* vertexMap = nullptr;
    vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexMap));
    std::memcpy(vertexMap, vertices, sizeof(vertices));
    vertexResource_->Unmap(0, nullptr);


    // マテリアルリソース生成
    materialResource_ = CreateBufferResource(device, sizeof(Material));
    materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
    materialData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
    materialData_->enableLighting = false; // スプライトはライティングしない
    materialData_->enableLighting = 0;
    materialData_->uvTransform = MakeIdentity4x4();

    // WVPリソース生成
    wvpResource_ = CreateBufferResource(device, sizeof(TransformationMatrix));
    wvpResource_->Map(0, nullptr, reinterpret_cast<void**>(&wvpData_));
    wvpData_->WVP = MakeIdentity4x4();
    wvpData_->World = MakeIdentity4x4();
    wvpData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };

    // 初期トランスフォーム
    transform_ = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {position.x, position.y, 0.0f} };

    // 初期状態として全体を表示
    SetTextureRect(0.0f, 0.0f, (float)metadata_.width, (float)metadata_.height);
}

void Sprite::Update() {
    // 必要に応じて更新処理
}

void Sprite::SetTextureRect(float left, float top, float width, float height) {
    float w = width / (float)metadata_.width;
    float h = height / (float)metadata_.height;
    float x = left / (float)metadata_.width;
    float y = top / (float)metadata_.height;

    materialData_->uvTransform = MakeIdentity4x4();
    materialData_->uvTransform.m[0][0] = w; // Scale X
    materialData_->uvTransform.m[1][1] = h; // Scale Y
    materialData_->uvTransform.m[3][0] = x; // Translate X
    materialData_->uvTransform.m[3][1] = y; // Translate Y
}

void Sprite::Draw(ID3D12GraphicsCommandList* commandList, const Matrix4x4& viewProjection) {
    // ワールド行列計算
    Matrix4x4 worldMatrix = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
    wvpData_->World = worldMatrix;
    wvpData_->WVP = Multiply(worldMatrix, viewProjection);

    // バッファセット
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(1, wvpResource_->GetGPUVirtualAddress());

    // TextureManagerからハンドルを取得してセット
    D3D12_GPU_DESCRIPTOR_HANDLE srvHandle = TextureManager::GetInstance()->GetSrvHandleGPU(textureName_);
    commandList->SetGraphicsRootDescriptorTable(2, srvHandle);

    // 6頂点描画
    commandList->DrawInstanced(6, 1, 0, 0);
}

void Sprite::DrawCustomSrv(ID3D12GraphicsCommandList* commandList, const Matrix4x4& viewProjection, D3D12_GPU_DESCRIPTOR_HANDLE customSrvHandle, UINT vertexCount, UINT startVertexLocation) {
    Matrix4x4 worldMatrix = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
    wvpData_->World = worldMatrix;
    wvpData_->WVP = Multiply(worldMatrix, viewProjection);

    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(1, wvpResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, customSrvHandle);

    commandList->DrawInstanced(vertexCount, 1, startVertexLocation, 0);
}

void Sprite::SetColor(const Vector4& color) {
    if (materialData_) {
        materialData_->color = color;
    }
}

void Sprite::DrawCentered(ID3D12GraphicsCommandList* commandList, const Matrix4x4& viewProjection, float cx, float cy, float width, float height, float rotZ, const Vector4& color) {
    constexpr float kMinDrawDimension = 0.1f;
    constexpr float kMinDrawAlpha = 0.001f;
    if (width <= kMinDrawDimension || height <= kMinDrawDimension || color.w <= kMinDrawAlpha) {
        return;
    }

    const float sx = width;
    const float sy = -height; // 正射影(+Y上)での上下反転補正
    const float cosR = std::cos(rotZ);
    const float sinR = std::sin(rotZ);
    transform_.scale = { sx, sy, 1.0f };
    transform_.rotate = { 0.0f, 0.0f, rotZ };
    transform_.translate = {
        cx - (0.5f * sx * cosR + 0.5f * sy * sinR),
        cy - (-0.5f * sx * sinR + 0.5f * sy * cosR),
        0.0f
    };
    SetColor(color);
    Draw(commandList, viewProjection);
}

void Sprite::DrawAnimatedRtPrompt(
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
    float iconWidth,
    float iconHeight) {
    if (!iconSprite || alpha <= 0.001f) {
        return;
    }

    constexpr float kDemoCycleSec = 1.20f;
    constexpr float kDemoPressDurationSec = 0.28f;
    constexpr float kTriggerThreshold = 0.05f;
    constexpr float kDemoPressScale = 0.85f;
    constexpr float kPressOffsetY = -4.5f;
    constexpr float kPressShrinkRatio = 0.07f;
    constexpr float kRippleMinSize = 24.0f;
    constexpr float kRippleMaxSize = 76.0f;
    constexpr float kRippleBaseAlpha = 0.82f;

    const float demoCycle = std::fmod(animTime, kDemoCycleSec);
    const bool demoPressing = (demoCycle < kDemoPressDurationSec);
    const float pressAmt = (isRtDown || rtValue > kTriggerThreshold)
        ? (std::max)(rtValue, isRtDown ? 1.0f : 0.0f)
        : (demoPressing ? std::sin((demoCycle / kDemoPressDurationSec) * std::numbers::pi_v<float>) * kDemoPressScale : 0.0f);

    const float dy = kPressOffsetY * pressAmt;
    const float sc = 1.0f - kPressShrinkRatio * pressAmt;
    const Vector4 rtCol = isRtDown
        ? Vector4{ 1.0f, 0.36f, 0.22f, alpha }
        : Vector4{ std::lerp(0.90f, 1.0f, pressAmt), std::lerp(0.95f, 0.72f, pressAmt), std::lerp(1.0f, 0.30f, pressAmt), alpha };

    if (rippleSprite && demoPressing) {
        const float ripT = demoCycle / kDemoPressDurationSec;
        const float ripSize = std::lerp(kRippleMinSize, kRippleMaxSize, ripT);
        rippleSprite->DrawCentered(commandList, viewProjection, cx, cy + dy, ripSize, ripSize, 0.0f,
            { 1.0f, 0.52f, 0.20f, (1.0f - ripT) * kRippleBaseAlpha * alpha });
    }
    iconSprite->DrawCentered(commandList, viewProjection, cx, cy + dy, iconWidth * sc, iconHeight * sc, 0.0f, rtCol);
}

} // namespace myEngine
