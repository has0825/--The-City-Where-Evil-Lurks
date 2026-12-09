#pragma once
#include <map>
#include <string>
#include <memory>
#include <d3d12.h>
#include "Model.h"

namespace myEngine {

/// <summary>3Dモデルの読み込みと共通データのキャッシュを管理するシングルトンクラス。</summary>
class ModelManager {
public:
    /// <summary>make_uniqueからコンストラクタを安全に呼び出すためのパスキー。</summary>
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class ModelManager;
    };

    /// <summary>Passkey Idiom 用の公開コンストラクタ（クラス内部からのみ生成可能）。</summary>
    explicit ModelManager(ConstructorKey) {}

    /// <summary>シングルトンインスタンスを取得する。</summary>
    static ModelManager* GetInstance();

    /// <summary>Direct3Dデバイスを設定し初期化する。</summary>
    void Initialize(ID3D12Device* device);

    /// <summary>指定パスのモデルを読み込み、Modelインスタンスを生成する。</summary>
    std::unique_ptr<Model> CreateModel(const std::string& directoryPath, const std::string& filename);

private:
    friend struct std::default_delete<ModelManager>;
    /// <summary>シングルトン用のデストラクタおよびコピー禁止定義。</summary>
    ~ModelManager() = default;
    ModelManager(const ModelManager&) = delete;
    ModelManager& operator=(const ModelManager&) = delete;

    static std::unique_ptr<ModelManager> sInstance_;

    /// <summary>指定ファイルからモデル共通データを読み込みキャッシュに登録する。</summary>
    void LoadModel(const std::string& directoryPath, const std::string& filename);

private:
    ID3D12Device* device_ = nullptr;
    // モデル共通データを unique_ptr で管理（プログラム終了時に自動解放）
    std::map<std::string, std::unique_ptr<ModelCommonData>> modelDatas_;
};

} // namespace myEngine
