#include "Model.h"
#include "DirectXCommon.h"
#include "WinApp.h"
#include <cassert>
#include <cstring>
#include <chrono>
#include <future>
#include <windows.h>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "SrvManager.h"
#include "GraphicsPipeline.h"

namespace myEngine {

static Microsoft::WRL::ComPtr<ID3D12Resource> CreateDefaultBuffer(
    ID3D12Device* device,
    const void* initData,
    UINT64 byteSize,
    Microsoft::WRL::ComPtr<ID3D12Resource>& uploadBuffer);

void Model::ReadNodeHierarchy(aiNode* node, Node& outNode) {
    aiMatrix4x4 aiLocalMatrix = node->mTransformation;
    aiLocalMatrix.Transpose();

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            outNode.localMatrix.m[i][j] = aiLocalMatrix[i][j];
        }
    }

    outNode.name = node->mName.C_Str();
    outNode.children.resize(node->mNumChildren);
    for (uint32_t i = 0; i < node->mNumChildren; ++i) {
        ReadNodeHierarchy(node->mChildren[i], outNode.children[i]);
    }
}

std::unique_ptr<Model> Model::CreateParticleModel(ID3D12Device* device) {
    std::unique_ptr<Model> model = std::make_unique<Model>();
    ModelData modelData;

    modelData.vertices.push_back({ { -1.0f, 1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } });
    modelData.vertices.push_back({ { 1.0f, 1.0f, 0.0f, 1.0f },  { 1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } });
    modelData.vertices.push_back({ { -1.0f, -1.0f, 0.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f } });
    modelData.vertices.push_back({ { 1.0f, -1.0f, 0.0f, 1.0f }, { 1.0f, 1.0f }, { 0.0f, 0.0f, -1.0f } });
    modelData.indices = { 0, 1, 2, 2, 1, 3 };

    model->Initialize(modelData, device);
    return model;
}

std::unique_ptr<Model> Model::CreateRingModel(ID3D12Device* device) {
    std::unique_ptr<Model> model = std::make_unique<Model>();
    ModelData modelData;

    const uint32_t kRingDivide = 32;
    const float kOuterRadius = 1.0f;
    const float kInnerRadius = 0.2f;
    const float radianPerDivide = 2.0f * 3.14159265358979323846f / float(kRingDivide);

    for (uint32_t index = 0; index < kRingDivide; ++index) {
        float s = std::sin(index * radianPerDivide);
        float c = std::cos(index * radianPerDivide);
        float sNext = std::sin((index + 1) * radianPerDivide);
        float cNext = std::cos((index + 1) * radianPerDivide);
        float u = float(index) / float(kRingDivide);
        float uNext = float(index + 1) / float(kRingDivide);

        VertexData v1 = { {-s * kOuterRadius, c * kOuterRadius, 0.0f, 1.0f}, {u, 0.0f}, {0.0f, 0.0f, -1.0f} };
        VertexData v2 = { {-sNext * kOuterRadius, cNext * kOuterRadius, 0.0f, 1.0f}, {uNext, 0.0f}, {0.0f, 0.0f, -1.0f} };
        VertexData v3 = { {-s * kInnerRadius, c * kInnerRadius, 0.0f, 1.0f}, {u, 1.0f}, {0.0f, 0.0f, -1.0f} };
        VertexData v4 = { {-sNext * kInnerRadius, cNext * kInnerRadius, 0.0f, 1.0f}, {uNext, 1.0f}, {0.0f, 0.0f, -1.0f} };

        uint32_t start = (uint32_t)modelData.vertices.size();
        modelData.vertices.push_back(v1);
        modelData.vertices.push_back(v2);
        modelData.vertices.push_back(v3);
        modelData.vertices.push_back(v4);

        modelData.indices.push_back(start + 2);
        modelData.indices.push_back(start + 0);
        modelData.indices.push_back(start + 1);

        modelData.indices.push_back(start + 2);
        modelData.indices.push_back(start + 1);
        modelData.indices.push_back(start + 3);
    }

    model->Initialize(modelData, device);
    return model;
}

std::unique_ptr<Model> Model::CreateCylinderModel(ID3D12Device* device) {
    std::unique_ptr<Model> model = std::make_unique<Model>();
    ModelData modelData;

    const uint32_t kCylinderDivide = 32;
    const float kTopRadius = 1.0f;
    const float kBottomRadius = 1.0f;
    const float kHeight = 3.0f;
    const float radianPerDivide = 2.0f * 3.14159265358979323846f / float(kCylinderDivide);

    for (uint32_t index = 0; index < kCylinderDivide; ++index) {
        float s = std::sin(index * radianPerDivide);
        float c = std::cos(index * radianPerDivide);
        float sNext = std::sin((index + 1) * radianPerDivide);
        float cNext = std::cos((index + 1) * radianPerDivide);
        float u = float(index) / float(kCylinderDivide);
        float uNext = float(index + 1) / float(kCylinderDivide);

        VertexData v1 = { {-s * kTopRadius, kHeight, c * kTopRadius, 1.0f}, {u, 0.0f}, {-s, 0.0f, c} };
        VertexData v2 = { {-sNext * kTopRadius, kHeight, cNext * kTopRadius, 1.0f}, {uNext, 0.0f}, {-sNext, 0.0f, cNext} };
        VertexData v3 = { {-s * kBottomRadius, 0.0f, c * kBottomRadius, 1.0f}, {u, 1.0f}, {-s, 0.0f, c} };
        VertexData v4 = { {-sNext * kBottomRadius, 0.0f, cNext * kBottomRadius, 1.0f}, {uNext, 1.0f}, {-sNext, 0.0f, cNext} };

        uint32_t start = (uint32_t)modelData.vertices.size();
        modelData.vertices.push_back(v1);
        modelData.vertices.push_back(v2);
        modelData.vertices.push_back(v3);
        modelData.vertices.push_back(v4);

        modelData.indices.push_back(start + 2);
        modelData.indices.push_back(start + 1);
        modelData.indices.push_back(start + 0);

        modelData.indices.push_back(start + 2);
        modelData.indices.push_back(start + 3);
        modelData.indices.push_back(start + 1);
    }

    model->Initialize(modelData, device);
    return model;
}

std::unique_ptr<Model> Model::CreateSphereModel(ID3D12Device* device) {
    std::unique_ptr<Model> model = std::make_unique<Model>();
    ModelData modelData;
    const uint32_t kSubdivision = 16;
    const float kLatStep = 3.1415926535f / float(kSubdivision);
    const float kLonStep = 2.0f * 3.1415926535f / float(kSubdivision);

    for (uint32_t lat = 0; lat <= kSubdivision; ++lat) {
        float phi = lat * kLatStep;
        for (uint32_t lon = 0; lon <= kSubdivision; ++lon) {
            float theta = lon * kLonStep;
            Vector3 p = { std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta) };
            modelData.vertices.push_back({ {p.x, p.y, p.z, 1.0f}, {(float)lon / kSubdivision, (float)lat / kSubdivision}, p });
        }
    }
    for (uint32_t lat = 0; lat < kSubdivision; ++lat) {
        for (uint32_t lon = 0; lon < kSubdivision; ++lon) {
            uint32_t v1 = lat * (kSubdivision + 1) + lon;
            uint32_t v2 = v1 + 1;
            uint32_t v3 = (lat + 1) * (kSubdivision + 1) + lon;
            uint32_t v4 = v3 + 1;
            modelData.indices.push_back(v1); modelData.indices.push_back(v2); modelData.indices.push_back(v3);
            modelData.indices.push_back(v3); modelData.indices.push_back(v2); modelData.indices.push_back(v4);
        }
    }
    model->Initialize(modelData, device);
    return model;
}

std::unique_ptr<Model> Model::CreateCocoonModel(ID3D12Device* device) {
    std::unique_ptr<Model> model = std::make_unique<Model>();
    ModelData modelData;

    const float kPi = 3.1415926535f;
    const uint32_t kSubLat = 32;
    const uint32_t kSubLon = 32;

    // 1. 糸の巻き付き凹凸・中央の軽いくびれを持つ紡錘形の繭本体
    auto evalCocoonSurface = [&](float phi, float theta) -> Vector3 {
        float v = phi / kPi; // 0(上端) 〜 1(下端)
        // 先端がやや細く中央に軽いくびれがある紡錘形プロファイル
        float spindle = std::pow((std::max)(0.0f, std::sin(phi)), 0.72f);
        float waist = 1.0f - 0.11f * std::exp(-((v - 0.48f) * (v - 0.48f)) / 0.022f);
        // 斜めに交差する糸の凹凸（複数の螺旋リッジを合成）
        float wrap1 = 0.055f * std::sin(7.0f * theta + 13.0f * phi);
        float wrap2 = 0.040f * std::cos(10.0f * theta - 11.0f * phi);
        float wrap3 = 0.028f * std::sin(17.0f * theta + 5.0f * phi);
        float asym  = 0.045f * std::sin(2.0f * theta + 3.0f * phi);
        float r = spindle * waist * (0.82f + wrap1 + wrap2 + wrap3 + asym);

        float y = std::cos(phi) * 1.15f;
        // わずかな有機的うねり
        float bendX = 0.04f * std::sin(phi * 2.0f);
        return { r * std::cos(theta) + bendX, y, r * std::sin(theta) };
    };

    for (uint32_t lat = 0; lat <= kSubLat; ++lat) {
        float phi = (static_cast<float>(lat) / static_cast<float>(kSubLat)) * kPi;
        for (uint32_t lon = 0; lon <= kSubLon; ++lon) {
            float theta = (static_cast<float>(lon) / static_cast<float>(kSubLon)) * 2.0f * kPi;
            Vector3 p = evalCocoonSurface(phi, theta);
            modelData.vertices.push_back({
                { p.x, p.y, p.z, 1.0f },
                { static_cast<float>(lon) / kSubLon, static_cast<float>(lat) / kSubLat },
                { 0.0f, 0.0f, 0.0f }
            });
        }
    }
    for (uint32_t lat = 0; lat < kSubLat; ++lat) {
        for (uint32_t lon = 0; lon < kSubLon; ++lon) {
            uint32_t v1 = lat * (kSubLon + 1) + lon;
            uint32_t v2 = v1 + 1;
            uint32_t v3 = (lat + 1) * (kSubLon + 1) + lon;
            uint32_t v4 = v3 + 1;
            modelData.indices.push_back(v1); modelData.indices.push_back(v2); modelData.indices.push_back(v3);
            modelData.indices.push_back(v3); modelData.indices.push_back(v2); modelData.indices.push_back(v4);
        }
    }

    // 本体のスムーズ法線を三角形から計算
    for (size_t i = 0; i + 2 < modelData.indices.size(); i += 3) {
        uint32_t i0 = modelData.indices[i];
        uint32_t i1 = modelData.indices[i + 1];
        uint32_t i2 = modelData.indices[i + 2];
        const Vector4& p0 = modelData.vertices[i0].position;
        const Vector4& p1 = modelData.vertices[i1].position;
        const Vector4& p2 = modelData.vertices[i2].position;
        Vector3 e1 = { p1.x - p0.x, p1.y - p0.y, p1.z - p0.z };
        Vector3 e2 = { p2.x - p0.x, p2.y - p0.y, p2.z - p0.z };
        Vector3 fn = {
            e1.y * e2.z - e1.z * e2.y,
            e1.z * e2.x - e1.x * e2.z,
            e1.x * e2.y - e1.y * e2.x
        };
        for (uint32_t idx : { i0, i1, i2 }) {
            modelData.vertices[idx].normal.x += fn.x;
            modelData.vertices[idx].normal.y += fn.y;
            modelData.vertices[idx].normal.z += fn.z;
        }
    }
    for (auto& v : modelData.vertices) {
        float len = std::sqrt(v.normal.x * v.normal.x + v.normal.y * v.normal.y + v.normal.z * v.normal.z);
        if (len > 0.0001f) {
            v.normal.x /= len; v.normal.y /= len; v.normal.z /= len;
        } else {
            v.normal = { 0.0f, 1.0f, 0.0f };
        }
    }

    // 2. 繭の表面に斜めに何重にも巻き付く立体的な糸の束（14本の螺旋バンド）を追加
    const int kNumStrands = 14;
    const int kSegs = 28;
    const int kRingSides = 5;
    for (int s = 0; s < kNumStrands; ++s) {
        float fs = static_cast<float>(s);
        float tilt = 0.45f + (s % 5) * 0.22f;
        float dirSign = (s % 2 == 0) ? 1.0f : -1.0f;
        float phase = fs * (2.0f * kPi / static_cast<float>(kNumStrands)) * 1.7f;
        float tubeR = 0.022f + (s % 3) * 0.008f;

        uint32_t baseVtx = static_cast<uint32_t>(modelData.vertices.size());
        for (int i = 0; i <= kSegs; ++i) {
            float u = static_cast<float>(i) / static_cast<float>(kSegs);
            float tAng = u * 2.0f * kPi;
            // 斜めに周回する繭表面上の点
            float phi = (kPi * 0.5f) + std::sin(tAng + phase) * tilt;
            float theta = phase + dirSign * tAng;
            Vector3 c = evalCocoonSurface(phi, theta);
            // 表面からわずかに外側へ浮かせて糸の束を立体的に見せる
            float outLen = std::sqrt(c.x * c.x + c.z * c.z);
            Vector3 outN = (outLen > 0.001f) ? Vector3{ c.x / outLen, c.y * 0.3f, c.z / outLen } : Vector3{ 1.0f, 0.0f, 0.0f };
            float onLen = std::sqrt(outN.x * outN.x + outN.y * outN.y + outN.z * outN.z);
            outN = { outN.x / onLen, outN.y / onLen, outN.z / onLen };
            c = { c.x + outN.x * (tubeR * 0.65f), c.y + outN.y * (tubeR * 0.65f), c.z + outN.z * (tubeR * 0.65f) };

            // 進行方向接線
            float tAngNext = tAng + 0.05f;
            Vector3 cNext = evalCocoonSurface((kPi * 0.5f) + std::sin(tAngNext + phase) * tilt, phase + dirSign * tAngNext);
            Vector3 tangent = { cNext.x - c.x, cNext.y - c.y, cNext.z - c.z };
            float tLen = std::sqrt(tangent.x * tangent.x + tangent.y * tangent.y + tangent.z * tangent.z);
            if (tLen > 0.0001f) { tangent.x /= tLen; tangent.y /= tLen; tangent.z /= tLen; }
            else { tangent = { 0.0f, 1.0f, 0.0f }; }

            // 直交基底 (outN, binorm)
            Vector3 binorm = {
                tangent.y * outN.z - tangent.z * outN.y,
                tangent.z * outN.x - tangent.x * outN.z,
                tangent.x * outN.y - tangent.y * outN.x
            };
            float bLen = std::sqrt(binorm.x * binorm.x + binorm.y * binorm.y + binorm.z * binorm.z);
            if (bLen > 0.0001f) { binorm.x /= bLen; binorm.y /= bLen; binorm.z /= bLen; }

            for (int j = 0; j <= kRingSides; ++j) {
                float rAng = (static_cast<float>(j) / static_cast<float>(kRingSides)) * 2.0f * kPi;
                float ca = std::cos(rAng);
                float sa = std::sin(rAng);
                Vector3 nrm = {
                    outN.x * ca + binorm.x * sa,
                    outN.y * ca + binorm.y * sa,
                    outN.z * ca + binorm.z * sa
                };
                Vector3 vp = {
                    c.x + nrm.x * tubeR,
                    c.y + nrm.y * tubeR,
                    c.z + nrm.z * tubeR
                };
                modelData.vertices.push_back({ { vp.x, vp.y, vp.z, 1.0f }, { u, static_cast<float>(j) / kRingSides }, nrm });
            }
        }
        for (int i = 0; i < kSegs; ++i) {
            for (int j = 0; j < kRingSides; ++j) {
                uint32_t v1 = baseVtx + i * (kRingSides + 1) + j;
                uint32_t v2 = v1 + 1;
                uint32_t v3 = baseVtx + (i + 1) * (kRingSides + 1) + j;
                uint32_t v4 = v3 + 1;
                modelData.indices.push_back(v1); modelData.indices.push_back(v2); modelData.indices.push_back(v3);
                modelData.indices.push_back(v3); modelData.indices.push_back(v2); modelData.indices.push_back(v4);
            }
        }
    }

    model->Initialize(modelData, device);
    return model;
}

std::unique_ptr<Model> Model::CreateDynamicRibbonModel(ID3D12Device* device, uint32_t maxStrands, uint32_t nodesPerStrand) {
    std::unique_ptr<Model> model = std::make_unique<Model>();
    model->ribbonMaxStrands_ = maxStrands;
    model->ribbonNodesPerStrand_ = nodesPerStrand;

    ModelData modelData;
    const uint32_t vertsPerStrand = nodesPerStrand * 2;
    const uint32_t totalVerts = maxStrands * vertsPerStrand;
    modelData.vertices.resize(totalVerts, { { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } });

    for (uint32_t s = 0; s < maxStrands; ++s) {
        uint32_t base = s * vertsPerStrand;
        for (uint32_t i = 0; i + 1 < nodesPerStrand; ++i) {
            uint32_t v0 = base + i * 2;
            uint32_t v1 = v0 + 1;
            uint32_t v2 = v0 + 2;
            uint32_t v3 = v0 + 3;
            // カメラ向きビルボードリボン（両面カリング対策で表裏両方登録）
            modelData.indices.push_back(v0); modelData.indices.push_back(v1); modelData.indices.push_back(v2);
            modelData.indices.push_back(v2); modelData.indices.push_back(v1); modelData.indices.push_back(v3);
            modelData.indices.push_back(v0); modelData.indices.push_back(v2); modelData.indices.push_back(v1);
            modelData.indices.push_back(v2); modelData.indices.push_back(v3); modelData.indices.push_back(v1);
        }
    }

    model->Initialize(modelData, device);
    // 毎フレームCPUからビルボードリボン頂点を高速更新するためUPLOADヒープバッファへ差し替え
    model->vertexResource_ = CreateBufferResource(device, sizeof(VertexData) * totalVerts);
    if (model->vertexResource_) {
        model->vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&model->mappedVertices_));
        model->vertexBufferView_.BufferLocation = model->vertexResource_->GetGPUVirtualAddress();
        model->vertexBufferView_.SizeInBytes = static_cast<UINT>(sizeof(VertexData) * totalVerts);
        model->vertexBufferView_.StrideInBytes = sizeof(VertexData);
        if (model->mappedVertices_) {
            std::memcpy(model->mappedVertices_, modelData.vertices.data(), sizeof(VertexData) * totalVerts);
        }
    }
    return model;
}

void Model::UpdateSilkRibbons(
    const Vector3* strandNodes,
    const float* strandWidths,
    const bool* strandActive,
    uint32_t strandCount,
    uint32_t nodesPerStrand,
    const Vector3& camPos) {
    if (!mappedVertices_ || nodesPerStrand < 2) return;
    uint32_t maxS = (std::min)(strandCount, ribbonMaxStrands_);
    uint32_t vertsPerStrand = nodesPerStrand * 2;

    auto norm3 = [](const Vector3& v) -> Vector3 {
        float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        return (l > 0.0001f) ? Vector3{ v.x / l, v.y / l, v.z / l } : Vector3{ 0.0f, 1.0f, 0.0f };
    };
    auto cross3 = [](const Vector3& a, const Vector3& b) -> Vector3 {
        return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
    };

    for (uint32_t s = 0; s < ribbonMaxStrands_; ++s) {
        uint32_t base = s * vertsPerStrand;
        if (s >= maxS || !strandActive[s]) {
            for (uint32_t v = 0; v < vertsPerStrand; ++v) {
                mappedVertices_[base + v].position = { 0.0f, 0.0f, 0.0f, 1.0f };
            }
            continue;
        }

        float halfW = strandWidths[s] * 0.5f;
        const Vector3* pts = strandNodes + s * nodesPerStrand;
        for (uint32_t i = 0; i < nodesPerStrand; ++i) {
            const Vector3& p = pts[i];
            Vector3 pPrev = (i > 0) ? pts[i - 1] : pts[i];
            Vector3 pNext = (i + 1 < nodesPerStrand) ? pts[i + 1] : pts[i];
            Vector3 tangent = norm3({ pNext.x - pPrev.x, pNext.y - pPrev.y, pNext.z - pPrev.z });
            Vector3 viewDir = norm3({ camPos.x - p.x, camPos.y - p.y, camPos.z - p.z });
            Vector3 side = norm3(cross3(tangent, viewDir));
            Vector3 normal = norm3(cross3(side, tangent));

            float u = static_cast<float>(i) / static_cast<float>(nodesPerStrand - 1);
            // 端はわずかに細く馴染ませる
            float edgeTaper = 0.75f + 0.25f * std::sin(u * 3.14159265f);
            float w = halfW * edgeTaper;

            uint32_t idxL = base + i * 2;
            uint32_t idxR = idxL + 1;
            mappedVertices_[idxL].position = { p.x - side.x * w, p.y - side.y * w, p.z - side.z * w, 1.0f };
            mappedVertices_[idxL].texcoord = { u, 0.0f };
            mappedVertices_[idxL].normal   = normal;

            mappedVertices_[idxR].position = { p.x + side.x * w, p.y + side.y * w, p.z + side.z * w, 1.0f };
            mappedVertices_[idxR].texcoord = { u, 1.0f };
            mappedVertices_[idxR].normal   = normal;
        }
    }
}

std::unique_ptr<Model> Model::CreateBoxModel(ID3D12Device* device) {
    std::unique_ptr<Model> model = std::make_unique<Model>();
    ModelData modelData;
    // 0,0,0 から 0,0,1 に向かう 0.1x0.1 のボックス
    Vector3 p[8] = {
        {-0.05f,-0.05f, 0}, {0.05f,-0.05f, 0}, {-0.05f, 0.05f, 0}, {0.05f, 0.05f, 0},
        {-0.05f,-0.05f, 1}, {0.05f,-0.05f, 1}, {-0.05f, 0.05f, 1}, {0.05f, 0.05f, 1}
    };
    uint32_t indices[] = {
        0,2,1, 1,2,3, 4,5,6, 5,7,6, 0,1,4, 1,5,4,
        2,6,3, 3,6,7, 0,4,2, 4,6,2, 1,3,5, 3,7,5
    };
    for (int i = 0; i < 8; i++) {
        modelData.vertices.push_back({ {p[i].x, p[i].y, p[i].z, 1.0f}, {0,0}, {0,0,0} });
    }
    for (uint32_t i : indices) {
        modelData.indices.push_back(i);
    }
    model->Initialize(modelData, device);
    return model;
}

/// <summary>
/// GLTF モデルの読み込み結果および共有 GPU バッファをキャッシュするためのデータ構造体。
/// </summary>
struct GLTFCacheData {
    std::unique_ptr<ModelCommonData> commonData;
    Node rootNode;
    std::map<std::string, Bone> bones;
    std::unique_ptr<Animation> animation;
};

static std::map<std::string, GLTFCacheData> s_GLTFCache;

void Model::ClearCache() {
    s_GLTFCache.clear();
}

std::unique_ptr<Model> Model::LoadGLTF(const std::string& filename, ID3D12Device* device) {
    WinApp::GetInstance()->ProcessMessage();

    std::unique_ptr<Model> model = std::make_unique<Model>();

    // キャッシュを検索（GPU バッファごと共有して即座に返す）
    auto it = s_GLTFCache.find(filename);
    if (it != s_GLTFCache.end()) {
        const auto& cache = it->second;
        model->rootNode_ = cache.rootNode;
        model->bones_ = cache.bones;
        if (cache.animation) {
            model->animation_ = std::make_unique<Animation>(*cache.animation);
        }
        model->Initialize(device, cache.commonData.get());
        model->transform_ = { {1.0f, 1.0f, 1.0f}, {0.0f, 3.1415f, 0.0f}, {0.0f, 0.0f, 0.0f} };
        return model;
    }

    // Assimp による巨大な OBJ / glTF の読み込み・解析はワーカースレッドで実行し、
    // メインスレッドはウィンドウメッセージを処理し続けて「応答なし」を防止する
    struct ParsedResult {
        bool success = false;
        std::string errorMsg;
        ModelData modelData;
        Node rootNode;
        std::map<std::string, Bone> bones;
        std::unique_ptr<Animation> animation;
    };

    auto parseFuture = std::async(std::launch::async, [filename]() -> ParsedResult {
        ParsedResult res;

        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(filename,
            aiProcess_Triangulate | aiProcess_GenNormals | aiProcess_LimitBoneWeights | aiProcess_ConvertToLeftHanded | aiProcess_PopulateArmatureData);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
            res.errorMsg = "Assimp Error: " + std::string(importer.GetErrorString()) + "\n";
            return res;
        }

        auto readNode = [](aiNode* node, Node& outNode, const auto& self) -> void {
            aiMatrix4x4 aiLocalMatrix = node->mTransformation;
            aiLocalMatrix.Transpose();
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < 4; ++j) {
                    outNode.localMatrix.m[i][j] = aiLocalMatrix[i][j];
                }
            }
            outNode.name = node->mName.C_Str();
            outNode.children.resize(node->mNumChildren);
            for (uint32_t i = 0; i < node->mNumChildren; ++i) {
                self(node->mChildren[i], outNode.children[i], self);
            }
        };

        if (scene->mRootNode) {
            readNode(scene->mRootNode, res.rootNode, readNode);
        }

        // メッシュの解析
        uint32_t vertexOffset = 0;
        for (unsigned int i = 0; i < scene->mNumMeshes; i++) {
            aiMesh* mesh = scene->mMeshes[i];

            struct Weight {
                uint32_t index;
                float weight;
            };
            std::vector<std::vector<Weight>> vertexWeights(mesh->mNumVertices);

            for (unsigned int b = 0; b < mesh->mNumBones; b++) {
                aiBone* aiBone = mesh->mBones[b];
                std::string boneName = aiBone->mName.C_Str();

                Bone bone;
                bone.name = boneName;
                bone.index = b;

                aiMatrix4x4 aiOffset = aiBone->mOffsetMatrix;
                aiOffset.Transpose();
                for (int r = 0; r < 4; r++)
                    for (int c = 0; c < 4; c++)
                        bone.offsetMatrix.m[r][c] = aiOffset[r][c];

                res.bones[boneName] = bone;

                for (unsigned int w = 0; w < aiBone->mNumWeights; w++) {
                    vertexWeights[aiBone->mWeights[w].mVertexId].push_back({ b, aiBone->mWeights[w].mWeight });
                }
            }

            // 頂点解析
            size_t prevSize = res.modelData.vertices.size();
            res.modelData.vertices.resize(prevSize + mesh->mNumVertices);
            for (unsigned int v = 0; v < mesh->mNumVertices; v++) {
                aiVector3D& position = mesh->mVertices[v];
                aiVector3D normal = mesh->HasNormals() ? mesh->mNormals[v] : aiVector3D(0.0f, 1.0f, 0.0f);
                aiVector3D texcoord = mesh->HasTextureCoords(0) ? mesh->mTextureCoords[0][v] : aiVector3D(0.0f, 0.0f, 0.0f);

                VertexData& vertex = res.modelData.vertices[prevSize + v];
                vertex = {};
                vertex.position = { position.x, position.y, position.z, 1.0f };
                vertex.normal = { normal.x, normal.y, normal.z };
                vertex.texcoord = { texcoord.x, texcoord.y };

                const auto& weights = vertexWeights[v];
                for (size_t w = 0; w < weights.size() && w < 4; w++) {
                    vertex.jointIndices[w] = weights[w].index;
                    vertex.jointWeights[w] = weights[w].weight;
                }
            }

            // インデックス解析
            res.modelData.indices.reserve(res.modelData.indices.size() + mesh->mNumFaces * 3);
            for (unsigned int j = 0; j < mesh->mNumFaces; j++) {
                aiFace& face = mesh->mFaces[j];
                assert(face.mNumIndices == 3);
                for (unsigned int k = 0; k < face.mNumIndices; k++) {
                    res.modelData.indices.push_back(face.mIndices[k] + vertexOffset);
                }
            }

            vertexOffset += mesh->mNumVertices;
        }

        if (res.modelData.vertices.empty()) {
            res.errorMsg = "Model Error: No vertices found in model file: " + filename + "\n";
            return res;
        }

        // アニメーションの読み込み（最初の1つ）
        if (scene->mNumAnimations > 0) {
            aiAnimation* aiAnim = scene->mAnimations[0];
            res.animation = std::make_unique<Animation>();
            res.animation->name = aiAnim->mName.C_Str();
            float ticksPerSecond = (float)aiAnim->mTicksPerSecond != 0 ? (float)aiAnim->mTicksPerSecond : 24.0f;
            res.animation->duration = (float)aiAnim->mDuration / ticksPerSecond;
            res.animation->ticksPerSecond = ticksPerSecond;

            for (unsigned int i = 0; i < aiAnim->mNumChannels; i++) {
                aiNodeAnim* aiChannel = aiAnim->mChannels[i];
                AnimationChannel channel;
                channel.nodeName = aiChannel->mNodeName.C_Str();

                for (unsigned int k = 0; k < aiChannel->mNumPositionKeys; k++) {
                    channel.positionKeys.push_back({ (float)aiChannel->mPositionKeys[k].mTime / ticksPerSecond,
                        { aiChannel->mPositionKeys[k].mValue.x, aiChannel->mPositionKeys[k].mValue.y, aiChannel->mPositionKeys[k].mValue.z } });
                }
                for (unsigned int k = 0; k < aiChannel->mNumRotationKeys; k++) {
                    channel.rotationKeys.push_back({ (float)aiChannel->mRotationKeys[k].mTime / ticksPerSecond,
                        { aiChannel->mRotationKeys[k].mValue.x, aiChannel->mRotationKeys[k].mValue.y, aiChannel->mRotationKeys[k].mValue.z, aiChannel->mRotationKeys[k].mValue.w } });
                }
                for (unsigned int k = 0; k < aiChannel->mNumScalingKeys; k++) {
                    channel.scaleKeys.push_back({ (float)aiChannel->mScalingKeys[k].mTime / ticksPerSecond,
                        { aiChannel->mScalingKeys[k].mValue.x, aiChannel->mScalingKeys[k].mValue.y, aiChannel->mScalingKeys[k].mValue.z } });
                }
                res.animation->channels.push_back(std::move(channel));
            }
        }

        res.success = true;
        return res;
    });

    // 解析完了までウィンドウメッセージを定期的に処理して「応答なし」を防止
    while (parseFuture.wait_for(std::chrono::milliseconds(16)) != std::future_status::ready) {
        WinApp::GetInstance()->ProcessMessage();
    }

    ParsedResult parsed = parseFuture.get();
    WinApp::GetInstance()->ProcessMessage();

    if (!parsed.success) {
        if (!parsed.errorMsg.empty()) {
            OutputDebugStringA(parsed.errorMsg.c_str());
        }
        return CreateParticleModel(device);
    }

    // 共有 GPU バッファを1回だけ生成してキャッシュに保存
    auto commonData = std::make_unique<ModelCommonData>();
    commonData->vertices = std::move(parsed.modelData.vertices);
    commonData->indices = std::move(parsed.modelData.indices);

    Microsoft::WRL::ComPtr<ID3D12Resource> vertexUploadBuffer;
    commonData->vertexResource = CreateDefaultBuffer(
        device,
        commonData->vertices.data(),
        sizeof(VertexData) * commonData->vertices.size(),
        vertexUploadBuffer);
    if (commonData->vertexResource) {
        commonData->vertexBufferView.BufferLocation = commonData->vertexResource->GetGPUVirtualAddress();
        commonData->vertexBufferView.SizeInBytes = static_cast<UINT>(sizeof(VertexData) * commonData->vertices.size());
        commonData->vertexBufferView.StrideInBytes = sizeof(VertexData);
    }

    Microsoft::WRL::ComPtr<ID3D12Resource> indexUploadBuffer;
    if (!commonData->indices.empty()) {
        commonData->indexResource = CreateDefaultBuffer(
            device,
            commonData->indices.data(),
            sizeof(uint32_t) * commonData->indices.size(),
            indexUploadBuffer);
        if (commonData->indexResource) {
            commonData->indexBufferView.BufferLocation = commonData->indexResource->GetGPUVirtualAddress();
            commonData->indexBufferView.SizeInBytes = static_cast<UINT>(sizeof(uint32_t) * commonData->indices.size());
            commonData->indexBufferView.Format = DXGI_FORMAT_R32_UINT;
        }
    }

    GLTFCacheData cache;
    cache.commonData = std::move(commonData);
    cache.rootNode = std::move(parsed.rootNode);
    cache.bones = std::move(parsed.bones);
    cache.animation = std::move(parsed.animation);

    auto& stored = (s_GLTFCache[filename] = std::move(cache));

    model->rootNode_ = stored.rootNode;
    model->bones_ = stored.bones;
    if (stored.animation) {
        model->animation_ = std::make_unique<Animation>(*stored.animation);
    }
    model->Initialize(device, stored.commonData.get());
    model->transform_ = { {1.0f, 1.0f, 1.0f}, {0.0f, 3.1415f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    return model;
}

void Model::Initialize(ID3D12Device* device, ModelCommonData* commonData) {
    commonData_ = commonData;

    materialResource_ = CreateBufferResource(device, sizeof(Material));
    Material* materialData = nullptr;
    materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));
    materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
    materialData->enableLighting = 1;
    materialData->uvTransform = MakeIdentity4x4();
    materialData->shininess = 10.0f;
    materialData->environmentCoefficient = environmentCoefficient_;
    materialResource_->Unmap(0, nullptr);

    // スキニング定数バッファの生成（共有メッシュでも個別にアニメーション可能にする）
    skinningResource_ = CreateBufferResource(device, sizeof(SkinningPalette));
    skinningResource_->Map(0, nullptr, reinterpret_cast<void**>(&skinningData_));
    for (int i = 0; i < kMaxBones; i++)
        skinningData_->boneMatrices[i] = MakeIdentity4x4();

    transform_ = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
}

// 頂点/インデックスバッファをDEFAULTヒープ（VRAM）に作成してデータをアップロードするヘルパー関数
static Microsoft::WRL::ComPtr<ID3D12Resource> CreateDefaultBuffer(
    ID3D12Device* device,
    const void* initData,
    UINT64 byteSize,
    Microsoft::WRL::ComPtr<ID3D12Resource>& uploadBuffer) {

    if (!device || !initData || byteSize == 0) {
        return nullptr;
    }

    D3D12_HEAP_PROPERTIES defaultHeapProps{};
    defaultHeapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC bufferDesc{};
    bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    bufferDesc.Width = byteSize;
    bufferDesc.Height = 1;
    bufferDesc.DepthOrArraySize = 1;
    bufferDesc.MipLevels = 1;
    bufferDesc.SampleDesc.Count = 1;
    bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    Microsoft::WRL::ComPtr<ID3D12Resource> defaultBuffer;
    HRESULT hr = device->CreateCommittedResource(
        &defaultHeapProps,
        D3D12_HEAP_FLAG_NONE,
        &bufferDesc,
        D3D12_RESOURCE_STATE_COPY_DEST,
        nullptr,
        IID_PPV_ARGS(&defaultBuffer));
    if (FAILED(hr) || !defaultBuffer) {
        return nullptr;
    }

    D3D12_HEAP_PROPERTIES uploadHeapProps{};
    uploadHeapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

    hr = device->CreateCommittedResource(
        &uploadHeapProps,
        D3D12_HEAP_FLAG_NONE,
        &bufferDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&uploadBuffer));
    if (FAILED(hr) || !uploadBuffer) {
        return nullptr;
    }

    void* mappedData = nullptr;
    hr = uploadBuffer->Map(0, nullptr, &mappedData);
    if (FAILED(hr) || !mappedData) {
        return nullptr;
    }
    std::memcpy(mappedData, initData, byteSize);
    uploadBuffer->Unmap(0, nullptr);

    DirectXCommon* dxCommon = DirectXCommon::GetInstance();
    ID3D12CommandQueue* commandQueue = dxCommon ? dxCommon->GetCommandQueue() : nullptr;
    if (!commandQueue) {
        return defaultBuffer;
    }
    
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> tempAllocator;
    hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&tempAllocator));
    if (FAILED(hr) || !tempAllocator) {
        return defaultBuffer;
    }
    
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> tempCmdList;
    hr = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, tempAllocator.Get(), nullptr, IID_PPV_ARGS(&tempCmdList));
    if (FAILED(hr) || !tempCmdList) {
        return defaultBuffer;
    }

    tempCmdList->CopyBufferRegion(defaultBuffer.Get(), 0, uploadBuffer.Get(), 0, byteSize);

    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = defaultBuffer.Get();
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    tempCmdList->ResourceBarrier(1, &barrier);

    tempCmdList->Close();

    ID3D12CommandList* cmdLists[] = { tempCmdList.Get() };
    commandQueue->ExecuteCommandLists(1, cmdLists);

    Microsoft::WRL::ComPtr<ID3D12Fence> fence;
    hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
    if (SUCCEEDED(hr) && fence) {
        HANDLE fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
        commandQueue->Signal(fence.Get(), 1);
        if (fence->GetCompletedValue() < 1) {
            fence->SetEventOnCompletion(1, fenceEvent);
            while (WaitForSingleObject(fenceEvent, 50) == WAIT_TIMEOUT) {
                WinApp::GetInstance()->ProcessMessage();
            }
        }
        CloseHandle(fenceEvent);
    }

    return defaultBuffer;
}

void Model::Initialize(const ModelData& modelData, ID3D12Device* device) {
    vertices_ = modelData.vertices;
    indices_ = modelData.indices;

    if (vertices_.empty()) {
        return;
    }

    Microsoft::WRL::ComPtr<ID3D12Resource> vertexUploadBuffer;
    vertexResource_ = CreateDefaultBuffer(device, vertices_.data(), sizeof(VertexData) * vertices_.size(), vertexUploadBuffer);
    if (!vertexResource_) {
        return;
    }
    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    vertexBufferView_.SizeInBytes = static_cast<UINT>(sizeof(VertexData) * vertices_.size());
    vertexBufferView_.StrideInBytes = sizeof(VertexData);

    Microsoft::WRL::ComPtr<ID3D12Resource> indexUploadBuffer;
    if (!indices_.empty()) {
        indexResource_ = CreateDefaultBuffer(device, indices_.data(), sizeof(uint32_t) * indices_.size(), indexUploadBuffer);
        if (indexResource_) {
            indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
            indexBufferView_.SizeInBytes = static_cast<UINT>(sizeof(uint32_t) * indices_.size());
            indexBufferView_.Format = DXGI_FORMAT_R32_UINT;
        }
    }

    materialResource_ = CreateBufferResource(device, sizeof(Material));
    Material* materialData = nullptr;
    materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));
    materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
    materialData->enableLighting = 1;
    materialData->uvTransform = MakeIdentity4x4();
    materialData->shininess = 10.0f;
    materialData->environmentCoefficient = environmentCoefficient_;
    materialResource_->Unmap(0, nullptr);

    // スキニング定数バッファの生成
    skinningResource_ = CreateBufferResource(device, sizeof(SkinningPalette));
    skinningResource_->Map(0, nullptr, reinterpret_cast<void**>(&skinningData_));
    for (int i = 0; i < kMaxBones; i++)
        skinningData_->boneMatrices[i] = MakeIdentity4x4();

    transform_ = { {1.0f, 1.0f, 1.0f}, {0.0f, 3.1415f, 0.0f}, {0.0f, 0.0f, 0.0f} };
}

void Model::UpdateAnimation(float deltaTime) {
    if (!animation_) return;

    animationTime_ += deltaTime;
    animationTime_ = std::fmod(animationTime_, animation_->duration);

    // ノードのローカル行列を更新
    auto applyAnim = [&](Node& node, const auto& self) -> void {
        for (const auto& channel : animation_->channels) {
            if (channel.nodeName == node.name) {
                Vector3 translate = channel.positionKeys.empty() ? Vector3{0,0,0} : channel.positionKeys[0].value;
                Quaternion rotate = channel.rotationKeys.empty() ? Quaternion{0,0,0,1} : channel.rotationKeys[0].value;
                Vector3 scale = channel.scaleKeys.empty() ? Vector3{1,1,1} : channel.scaleKeys[0].value;

                // Position
                if (channel.positionKeys.size() > 1) {
                    for (size_t i = 0; i < channel.positionKeys.size() - 1; ++i) {
                        if (animationTime_ < channel.positionKeys[i + 1].time) {
                            float t = (animationTime_ - channel.positionKeys[i].time) / (channel.positionKeys[i + 1].time - channel.positionKeys[i].time);
                            translate = Lerp(channel.positionKeys[i].value, channel.positionKeys[i + 1].value, t);
                            break;
                        }
                    }
                    if (animationTime_ >= channel.positionKeys.back().time) translate = channel.positionKeys.back().value;
                }
                
                // Rotation
                if (channel.rotationKeys.size() > 1) {
                    for (size_t i = 0; i < channel.rotationKeys.size() - 1; ++i) {
                        if (animationTime_ < channel.rotationKeys[i + 1].time) {
                            float t = (animationTime_ - channel.rotationKeys[i].time) / (channel.rotationKeys[i + 1].time - channel.rotationKeys[i].time);
                            rotate = Slerp(channel.rotationKeys[i].value, channel.rotationKeys[i + 1].value, t);
                            break;
                        }
                    }
                    if (animationTime_ >= channel.rotationKeys.back().time) rotate = channel.rotationKeys.back().value;
                }

                // Scale
                if (channel.scaleKeys.size() > 1) {
                    for (size_t i = 0; i < channel.scaleKeys.size() - 1; ++i) {
                        if (animationTime_ < channel.scaleKeys[i + 1].time) {
                            float t = (animationTime_ - channel.scaleKeys[i].time) / (channel.scaleKeys[i + 1].time - channel.scaleKeys[i].time);
                            scale = Lerp(channel.scaleKeys[i].value, channel.scaleKeys[i + 1].value, t);
                            break;
                        }
                    }
                    if (animationTime_ >= channel.scaleKeys.back().time) scale = channel.scaleKeys.back().value;
                }

                Matrix4x4 scaleMatrix = Matrix4x4MakeScaleMatrix(scale);
                Matrix4x4 rotateMatrix = MakeRotateMatrixFromQuaternion(rotate);
                Matrix4x4 translateMatrix = MakeTranslateMatrix(translate);
                node.localMatrix = Multiply(Multiply(scaleMatrix, rotateMatrix), translateMatrix);
                
                break;
            }
        }
        for (auto& child : node.children) self(child, self);
    };
    applyAnim(rootNode_, applyAnim);

    ComputeSkinningMatrices(rootNode_, MakeIdentity4x4());
}

void Model::ComputeSkinningMatrices(Node& node, const Matrix4x4& parentMatrix) {
    Matrix4x4 globalMatrix = Multiply(node.localMatrix, parentMatrix);

    if (bones_.count(node.name)) {
        const auto& bone = bones_[node.name];
        skinningData_->boneMatrices[bone.index] = Multiply(bone.offsetMatrix, globalMatrix);
    }

    for (auto& child : node.children) {
        ComputeSkinningMatrices(child, globalMatrix);
    }
}

void Model::Update() {
}

void Model::SetEnvironmentCoefficient(float coefficient) {
    environmentCoefficient_ = coefficient;
    if (materialResource_) {
        Material* materialData = nullptr;
        materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));
        materialData->environmentCoefficient = environmentCoefficient_;
        materialResource_->Unmap(0, nullptr);
    }
}

void Model::SetColor(const Vector4& color) {
    if (materialResource_) {
        Material* materialData = nullptr;
        materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));
        materialData->color = color;
        materialResource_->Unmap(0, nullptr);
    }
}


void Model::Draw(ID3D12GraphicsCommandList* commandList) {
    D3D12_VERTEX_BUFFER_VIEW* vbView = nullptr;
    D3D12_INDEX_BUFFER_VIEW* ibView = nullptr;
    UINT indexCount = 0;

    if (commonData_) {
        vbView = &commonData_->vertexBufferView;
        ibView = &commonData_->indexBufferView;
        indexCount = (UINT)commonData_->indices.size();
    } else {
        vbView = &vertexBufferView_;
        ibView = &indexBufferView_;
        indexCount = (UINT)indices_.size();
    }

    commandList->IASetVertexBuffers(0, 1, vbView);
    commandList->IASetIndexBuffer(ibView);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);
}

void Model::Draw(
    ID3D12GraphicsCommandList* commandList,
    UINT instanceCount,
    D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle,
    D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandle) {

    D3D12_VERTEX_BUFFER_VIEW* vbView = nullptr;
    D3D12_INDEX_BUFFER_VIEW* ibView = nullptr;
    UINT indexCount = 0;

    if (commonData_) {
        vbView = &commonData_->vertexBufferView;
        ibView = &commonData_->indexBufferView;
        indexCount = (UINT)commonData_->indices.size();
    } else {
        vbView = &vertexBufferView_;
        ibView = &indexBufferView_;
        indexCount = (UINT)indices_.size();
    }

    commandList->IASetVertexBuffers(0, 1, vbView);
    commandList->IASetIndexBuffer(ibView);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, textureSrvHandle);
    commandList->SetGraphicsRootDescriptorTable(1, instancingSrvHandle);
    commandList->DrawIndexedInstanced(indexCount, instanceCount, 0, 0, 0);
}

void Model::DrawModel(
    ID3D12GraphicsCommandList* commandList,
    D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle,
    D3D12_GPU_DESCRIPTOR_HANDLE environmentSrvHandle) {
    D3D12_VERTEX_BUFFER_VIEW* vbView = nullptr;
    D3D12_INDEX_BUFFER_VIEW* ibView = nullptr;
    UINT indexCount = 0;

    if (commonData_) {
        vbView = &commonData_->vertexBufferView;
        ibView = &commonData_->indexBufferView;
        indexCount = (UINT)commonData_->indices.size();
    } else {
        vbView = &vertexBufferView_;
        ibView = &indexBufferView_;
        indexCount = (UINT)indices_.size();
    }

    commandList->IASetVertexBuffers(0, 1, vbView);
    commandList->IASetIndexBuffer(ibView);
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, textureSrvHandle);
    commandList->SetGraphicsRootDescriptorTable(3, environmentSrvHandle);
    
    // スキニング用バッファをセット
    if (skinningResource_) {
        commandList->SetGraphicsRootConstantBufferView(6, skinningResource_->GetGPUVirtualAddress());
    }

    commandList->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);
}

void Model::PrepareDraw(
    ID3D12GraphicsCommandList* commandList,
    D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle,
    D3D12_GPU_DESCRIPTOR_HANDLE environmentSrvHandle) {
    D3D12_VERTEX_BUFFER_VIEW* vbView = nullptr;
    D3D12_INDEX_BUFFER_VIEW* ibView = nullptr;

    if (commonData_) {
        vbView = &commonData_->vertexBufferView;
        ibView = &commonData_->indexBufferView;
    } else {
        vbView = &vertexBufferView_;
        ibView = &indexBufferView_;
    }

    commandList->IASetVertexBuffers(0, 1, vbView);
    commandList->IASetIndexBuffer(ibView);
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, textureSrvHandle);
    commandList->SetGraphicsRootDescriptorTable(3, environmentSrvHandle);

    if (skinningResource_) {
        commandList->SetGraphicsRootConstantBufferView(6, skinningResource_->GetGPUVirtualAddress());
    }
}

void Model::DrawPrepared(ID3D12GraphicsCommandList* commandList) {
    UINT indexCount = commonData_ ? (UINT)commonData_->indices.size() : (UINT)indices_.size();
    commandList->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);
}

void Model::DrawSkinningModel(
    ID3D12GraphicsCommandList* commandList,
    const AdvAnim::SkinCluster& skinCluster,
    D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle,
    D3D12_GPU_DESCRIPTOR_HANDLE environmentSrvHandle,
    D3D12_GPU_VIRTUAL_ADDRESS transformationMatrixAddress,
    D3D12_GPU_VIRTUAL_ADDRESS directionalLightAddress,
    D3D12_GPU_VIRTUAL_ADDRESS cameraAddress) {

    // --- CSによるスキニング実行 ---
    SrvManager* srvManager = SrvManager::GetInstance();
    //srvManager->PreDraw(); // すでにセットされているはず

    // ルートシグネチャとPSOのセット（Compute用）
    GraphicsPipeline* pipeline = GraphicsPipeline::GetInstance();
    commandList->SetComputeRootSignature(pipeline->GetComputeRootSignature());
    commandList->SetPipelineState(pipeline->GetSkinningComputePipelineState());

    // [0] t0, t1, t2 (Descriptor Table)
    srvManager->SetComputeRootDescriptorTable(0, skinCluster.paletteSrvIndex);
    
    // [1] u0 (OutputVertices)
    srvManager->SetComputeRootDescriptorTable(1, skinCluster.outputVertexUavIndex);

    // [2] b0 (SkinningInformation)
    commandList->SetComputeRootConstantBufferView(2, skinCluster.infoResource->GetGPUVirtualAddress());

    // Dispatch
    const size_t vertexCount = commonData_ ? commonData_->vertices.size() : vertices_.size();
    commandList->Dispatch(UINT(vertexCount + 1023) / 1024, 1, 1);

    // バリア (UAV -> Vertex Buffer)
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource = skinCluster.outputVertexResource.Get();
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    commandList->ResourceBarrier(1, &barrier);

    // --- 描画処理 ---
    const D3D12_INDEX_BUFFER_VIEW* ibView = nullptr;
    UINT indexCount = 0;

    if (commonData_) {
        ibView = &commonData_->indexBufferView;
        indexCount = (UINT)commonData_->indices.size();
    } else {
        ibView = &indexBufferView_;
        indexCount = (UINT)indices_.size();
    }

    // ★ここでグラフィックス用のパイプラインとルートシグネチャを再セットする
    commandList->SetGraphicsRootSignature(pipeline->GetSkinningRootSignature());
    commandList->SetPipelineState(pipeline->GetSkinningPipelineState());

    commandList->IASetVertexBuffers(0, 1, &skinCluster.outputVertexBufferView);
    commandList->IASetIndexBuffer(ibView);
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // 各種定数バッファとテクスチャの再セット（ルートシグネチャ変更によりクリアされるため）
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixAddress);
    // [2] MatrixPalette (b0, VS) は CSで計算済みのため不要（または空のデスクリプタをセット）
    // [3] Texture
    commandList->SetGraphicsRootDescriptorTable(3, textureSrvHandle);
    // [4] Environment Map
    commandList->SetGraphicsRootDescriptorTable(4, environmentSrvHandle);
    // [5] Directional Light
    commandList->SetGraphicsRootConstantBufferView(5, directionalLightAddress);
    // [6] Camera
    commandList->SetGraphicsRootConstantBufferView(6, cameraAddress);

    commandList->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);

    // バリアを戻す (Vertex Buffer -> UAV) 次回のDispatchのため
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    commandList->ResourceBarrier(1, &barrier);
}

void Model::SetLightingEnabled(bool enabled) {
    if (materialResource_) {
        Material* materialData = nullptr;
        materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));
        materialData->enableLighting = enabled ? 1 : 0;
        materialResource_->Unmap(0, nullptr);
    }
}

} // namespace myEngine
