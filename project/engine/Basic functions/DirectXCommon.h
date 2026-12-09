#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <chrono>
#include <memory>
#include <thread>

namespace myEngine {

// 前方宣言
class WinApp;

/// <summary>
/// DirectX12 のデバイス・コマンド・スワップチェーン・深度バッファ・フェンスを一括管理するシングルトンクラス。
/// </summary>
class DirectXCommon {
public:
    /// <summary>make_uniqueからコンストラクタを安全に呼び出すためのパスキー。</summary>
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class DirectXCommon;
    };

    /// <summary>Passkey Idiom 用の公開コンストラクタ（クラス内部からのみ生成可能）。</summary>
    explicit DirectXCommon(ConstructorKey) {}

    /// <summary>
    /// シングルトンインスタンスを取得します。
    /// </summary>
    static DirectXCommon* GetInstance();

    /// <summary>
    /// DirectX12 の各種オブジェクトを生成して初期化します。
    /// </summary>
    void Initialize(WinApp* winApp);

    /// <summary>
    /// GPU 処理の完了を待機してリソースを解放します。
    /// </summary>
    void Finalize();

    /// <summary>
    /// 1フレームの描画前処理（バリア遷移・クリア）と描画後処理（実行・Present・同期）を行います。
    /// </summary>
    void PreDraw();
    void PostDraw();

    /// <summary>
    /// 60FPS 固定用の時間計測を初期化・更新します。
    /// </summary>
    void InitializeFixFPS();
    void UpdateFixFPS();

    /// <summary>
    /// DirectX12 の各種オブジェクト・ハンドル・ディスクリプタサイズを取得します。
    /// </summary>
    ID3D12Device* GetDevice() const { return device_.Get(); }
    ID3D12GraphicsCommandList* GetCommandList() const { return commandList_.Get(); }
    ID3D12CommandQueue* GetCommandQueue() const { return commandQueue_.Get(); }
    IDXGISwapChain4* GetSwapChain() const { return swapChain_.Get(); }
    ID3D12DescriptorHeap* GetRtvDescriptorHeap() const { return rtvDescriptorHeap_.Get(); }
    D3D12_RENDER_TARGET_VIEW_DESC GetRtvDesc() const { return rtvDesc_; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetDsvHandle() const { return dsvDescriptorHeap_->GetCPUDescriptorHandleForHeapStart(); }
    UINT GetBackBufferCount() const { return kBackBufferCount_; }
    ID3D12CommandAllocator* GetCommandAllocator() const { return commandAllocator_.Get(); }
    D3D12_CPU_DESCRIPTOR_HANDLE GetCurrentBackBufferRtvHandle() const { return rtvHandles_[swapChain_->GetCurrentBackBufferIndex()]; }
    ID3D12Resource* GetCurrentBackBufferResource() const { return backBuffers_[swapChain_->GetCurrentBackBufferIndex()].Get(); }
    UINT GetDescriptorSizeSRV() const { return device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV); }
    UINT GetDescriptorSizeRTV() const { return device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV); }
    D3D12_CPU_DESCRIPTOR_HANDLE GetRenderTextureRtvHandle() const { return rtvHandles_[2]; }
    ID3D12Resource* GetDepthStencilResource() const { return depthStencilResource_.Get(); }

    /// <summary>
    /// 深度バッファのリソース状態を安全に遷移させます。
    /// </summary>
    void TransitionDepthStencilState(D3D12_RESOURCE_STATES newState);

    /// <summary>
    /// 指定タイプのディスクリプタヒープを生成します。
    /// </summary>
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(
        D3D12_DESCRIPTOR_HEAP_TYPE type, UINT numDescriptors, bool shaderVisible);

    /// <summary>
    /// バックバッファのクリアカラーを設定します。
    /// </summary>
    void SetClearColor(float r, float g, float b, float a) {
        clearColor_[0] = r;
        clearColor_[1] = g;
        clearColor_[2] = b;
        clearColor_[3] = a;
    }

private:
    friend struct std::default_delete<DirectXCommon>;
    ~DirectXCommon() = default;
    DirectXCommon(const DirectXCommon&) = delete;
    const DirectXCommon& operator=(const DirectXCommon&) = delete;

    static std::unique_ptr<DirectXCommon> sInstance_;

    /// <summary>
    /// デバイス・コマンドキュー・スワップチェーン・RTV・深度バッファ・フェンスを順に生成します。
    /// </summary>
    void CreateDevice();
    void CreateCommandQueue();
    void CreateSwapChain(WinApp* winApp);
    void CreateRenderTarget();
    void CreateDepthBuffer(WinApp* winApp);
    void CreateFence();

private:
    Microsoft::WRL::ComPtr<IDXGIFactory7> dxgiFactory_;
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator_;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;
    Microsoft::WRL::ComPtr<IDXGISwapChain4> swapChain_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvDescriptorHeap_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvDescriptorHeap_;
    Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;

    static const UINT kBackBufferCount_ = 2;
    static const UINT kRtvDescriptorCount = 3; // 2 for swapchain, 1 for render texture
    Microsoft::WRL::ComPtr<ID3D12Resource> backBuffers_[kBackBufferCount_];
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles_[kRtvDescriptorCount];
    D3D12_RENDER_TARGET_VIEW_DESC rtvDesc_{};

    Microsoft::WRL::ComPtr<ID3D12Fence> fence_;
    UINT64 fenceValue_ = 0;
    HANDLE fenceEvent_ = nullptr;

    D3D12_VIEWPORT viewport_{};
    D3D12_RECT scissorRect_{};
    bool isFirstFrame_ = true;
    D3D12_RESOURCE_STATES depthStencilState_ = D3D12_RESOURCE_STATE_DEPTH_WRITE;

private:
    float clearColor_[4] = { 0.1f, 0.25f, 0.5f, 1.0f };

    // FPS固定用時間記録
    std::chrono::steady_clock::time_point referenceTime_;
};

} // namespace myEngine
