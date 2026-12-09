#pragma once
#include <d3d12.h>
#include <dxcapi.h>
#include <wrl.h>
#include <string>
#include <fstream>
#include <map>
#include <memory>

namespace myEngine {

/// <summary>
/// 描画時に使用するブレンドモード種別。
/// </summary>
enum BlendMode {
    kBlendModeNone,       // ブレンドなし
    kBlendModeNormal,     // 通常αブレンド
    kBlendModeAdd,        // 加算
    kBlendModeSubtract,   // 減算
    kBlendModeMultiply,   // 乗算
    kBlendModeAlphaClip,  // アルファクリッピング用
    kCountOfBlendMode,    // カウント用
};

/// <summary>
/// 各種シェーダーのコンパイルと RootSignature / PipelineStateObject (PSO) を一括管理するシングルトンクラス。
/// </summary>
class GraphicsPipeline {
public:
    /// <summary>make_uniqueからコンストラクタを安全に呼び出すためのパスキー。</summary>
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class GraphicsPipeline;
    };

    /// <summary>Passkey Idiom 用の公開コンストラクタ（クラス内部からのみ生成可能）。</summary>
    explicit GraphicsPipeline(ConstructorKey) {}

    /// <summary>
    /// シングルトンインスタンスを取得します。
    /// </summary>
    static GraphicsPipeline* GetInstance();

    /// <summary>
    /// 全描画パス・コンピュートパス用のルートシグネチャと PSO を生成・初期化します。
    /// </summary>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// 各種描画パス（基本・Object3D・Skybox・NightSky・パーティクル・スキニング・GPUパーティクル・スプライト・ポストエフェクト）用の
    /// RootSignature および PipelineState を取得します。
    /// </summary>
    ID3D12RootSignature* GetRootSignature() const { return rootSignature_.Get(); }
    ID3D12PipelineState* GetPipelineState(BlendMode blendMode) const { return pipelineStates_.at(blendMode).Get(); }

    // Skybox用ゲッター
    ID3D12PipelineState* GetSkyboxPipelineState() const { return skyboxPipelineState_.Get(); }

    // ★追加：Object3d（キャラクターモデル）用のゲッター
    ID3D12RootSignature* GetObject3dRootSignature() const { return object3dRootSignature_.Get(); }

    // ★追加：Skydome（天球）専用のゲッター（Zバッファ書き込みなし・最遠面固定シェーダー）
    ID3D12PipelineState* GetSkydomePipelineState() const { return skydomePipelineState_.Get(); }
    ID3D12RootSignature* GetSkydomeRootSignature() const { return skydomeRootSignature_.Get(); }

    // 夜空背景（NightSky）専用のゲッター
    ID3D12PipelineState* GetNightSkyPipelineState() const { return nightSkyPipelineState_.Get(); }
    ID3D12RootSignature* GetNightSkyRootSignature() const { return nightSkyRootSignature_.Get(); }

    // 花火パーティクル専用（ソフトグロー加算合成）ゲッター
    ID3D12PipelineState* GetFireworkParticlePipelineState() const { return fireworkParticlePipelineState_.Get(); }

    // 雲・スモークパーティクル専用（通常アルファブレンド）ゲッター
    ID3D12PipelineState* GetSmokeParticlePipelineState() const { return smokeParticlePipelineState_.Get(); }

    // 邪悪なオーラ専用（FBM+ドメインワーピング：通常ブレンド / 加算グロー）ゲッター
    ID3D12PipelineState* GetEvilAuraPipelineState() const { return evilAuraPipelineState_.Get(); }
    ID3D12PipelineState* GetEvilAuraGlowPipelineState() const { return evilAuraGlowPipelineState_.Get(); }
    	ID3D12PipelineState* GetObject3dPipelineState() { return object3dPipelineState_.Get(); }
        ID3D12PipelineState* GetObject3dBlendNormalPipelineState() { return object3dBlendNormalPipelineState_.Get(); }
	ID3D12RootSignature* GetSkinningRootSignature() { return skinningRootSignature_.Get(); }
	ID3D12PipelineState* GetSkinningPipelineState() { return skinningPipelineState_.Get(); }
	ID3D12RootSignature* GetComputeRootSignature() { return computeRootSignature_.Get(); }
	ID3D12PipelineState* GetSkinningComputePipelineState() { return skinningComputePipelineState_.Get(); }
	ID3D12RootSignature* GetGpuParticleRootSignature() { return gpuParticleRootSignature_.Get(); }
	ID3D12PipelineState* GetGpuParticlePipelineState() { return gpuParticlePipelineState_.Get(); }
	ID3D12RootSignature* GetGpuParticleInitializeRootSignature() { return gpuParticleInitializeRootSignature_.Get(); }
	ID3D12PipelineState* GetGpuParticleInitializePipelineState() { return gpuParticleInitializePipelineState_.Get(); }
	ID3D12RootSignature* GetGpuParticleEmitRootSignature() { return gpuParticleEmitRootSignature_.Get(); }
	ID3D12PipelineState* GetGpuParticleEmitPipelineState() { return gpuParticleEmitPipelineState_.Get(); }
	ID3D12RootSignature* GetGpuParticleUpdateRootSignature() { return gpuParticleUpdateRootSignature_.Get(); }
	ID3D12PipelineState* GetGpuParticleUpdatePipelineState() { return gpuParticleUpdatePipelineState_.Get(); }
    ID3D12PipelineState* GetFullscreenPipelineState() const { return copyImagePipelineState_.Get(); }
    ID3D12PipelineState* GetGrayscalePipelineState() const { return grayscalePipelineState_.Get(); }
    ID3D12PipelineState* GetSepiaPipelineState() const { return sepiaPipelineState_.Get(); }
    ID3D12PipelineState* GetVignettePipelineState() const { return vignettePipelineState_.Get(); }
    ID3D12PipelineState* GetBoxFilterPipelineState() const { return boxFilterPipelineState_.Get(); }
    ID3D12PipelineState* GetLuminanceOutlinePipelineState() const { return luminanceOutlinePipelineState_.Get(); }
    // Sprite pipeline getters
    ID3D12RootSignature* GetSpriteRootSignature() const { return spriteRootSignature_.Get(); }
    ID3D12PipelineState* GetSpritePipelineState() const { return spritePipelineState_.Get(); }
    ID3D12PipelineState* GetRadialBlurPipelineState() const { return radialBlurPipelineState_.Get(); }
    ID3D12PipelineState* GetDissolvePipelineState() const { return dissolvePipelineState_.Get(); }
    ID3D12PipelineState* GetRandomPipelineState() const { return randomPipelineState_.Get(); }
    ID3D12RootSignature* GetFullscreenRootSignature() const { return copyImageRootSignature_.Get(); }
    ID3D12RootSignature* GetDissolveRootSignature() const { return dissolveRootSignature_.Get(); }
    ID3D12PipelineState* GetDepthOutlinePipelineState() const { return depthOutlinePipelineState_.Get(); }
    ID3D12RootSignature* GetDepthOutlineRootSignature() const { return depthOutlineRootSignature_.Get(); }


private:
    friend struct std::default_delete<GraphicsPipeline>;
    ~GraphicsPipeline() = default;
    GraphicsPipeline(const GraphicsPipeline&) = delete;
    GraphicsPipeline& operator=(const GraphicsPipeline&) = delete;

    static std::unique_ptr<GraphicsPipeline> sInstance_;

    /// <summary>
    /// 指定された HLSL ファイルを DXC でコンパイルしてシェーダーバイナリを返します。
    /// </summary>
    Microsoft::WRL::ComPtr<IDxcBlob> CompileShader(
        const std::wstring& filePath,
        const wchar_t* profile,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    std::map<BlendMode, Microsoft::WRL::ComPtr<ID3D12PipelineState>> pipelineStates_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> skyboxPipelineState_;

    // ★追加：Object3d（キャラクターモデル）用のメンバ変数
    Microsoft::WRL::ComPtr<ID3D12RootSignature> object3dRootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> object3dPipelineState_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> object3dBlendNormalPipelineState_;

    // ★追加：Skydome（天球）専用パイプラインステート
    Microsoft::WRL::ComPtr<ID3D12PipelineState> skydomePipelineState_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> skydomeRootSignature_;

    // 夜空背景（NightSky）専用パイプラインステート
    Microsoft::WRL::ComPtr<ID3D12PipelineState> nightSkyPipelineState_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> nightSkyRootSignature_;

    // 花火パーティクル専用パイプラインステート
    Microsoft::WRL::ComPtr<ID3D12PipelineState> fireworkParticlePipelineState_;

    // 雲・スモークパーティクル専用パイプラインステート
    Microsoft::WRL::ComPtr<ID3D12PipelineState> smokeParticlePipelineState_;

    // 邪悪なオーラ専用パイプラインステート（通常α / 加算グロー）
    Microsoft::WRL::ComPtr<ID3D12PipelineState> evilAuraPipelineState_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> evilAuraGlowPipelineState_;

    	Microsoft::WRL::ComPtr<ID3D12RootSignature> skinningRootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> skinningPipelineState_;

	Microsoft::WRL::ComPtr<ID3D12RootSignature> computeRootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> skinningComputePipelineState_;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> gpuParticleRootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> gpuParticlePipelineState_;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> gpuParticleInitializeRootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> gpuParticleInitializePipelineState_;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> gpuParticleEmitRootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> gpuParticleEmitPipelineState_;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> gpuParticleUpdateRootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> gpuParticleUpdatePipelineState_;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> copyImageRootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> copyImagePipelineState_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> grayscalePipelineState_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> sepiaPipelineState_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> vignettePipelineState_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> boxFilterPipelineState_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> luminanceOutlinePipelineState_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> radialBlurPipelineState_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> dissolvePipelineState_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> randomPipelineState_;
	    Microsoft::WRL::ComPtr<ID3D12RootSignature> dissolveRootSignature_;
    // Sprite pipeline members
    Microsoft::WRL::ComPtr<ID3D12RootSignature> spriteRootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> spritePipelineState_;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> depthOutlineRootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> depthOutlinePipelineState_;


    std::ofstream logStream_;
    bool isInitialized_ = false;
};

} // namespace myEngine
