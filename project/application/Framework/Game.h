#pragma once
#include "Framework.h"
#include "SceneFactory.h" // ファクトリーを持つ

/// <summary>
/// アプリケーション全体の初期化・更新・描画とシーン管理の実行を担うゲーム本体クラス。
/// </summary>
class Game : public myEngine::Framework {
public:
    /// <summary>
    /// ゲーム全体の初期化・終了・更新・描画を行います。
    /// </summary>
    void Initialize() override;
    void Finalize() override;
    void Update() override;
    void Draw() override;

private:
    // 工場の実体を持つ（SceneManagerにはポインタを渡す）
    std::unique_ptr<SceneFactory> sceneFactory_;
};
