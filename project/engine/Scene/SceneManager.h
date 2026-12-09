#pragma once
#include "BaseScene.h"
#include "AbstractSceneFactory.h"
#include <string>
#include <memory>

namespace myEngine {

/// <summary>
/// ゲーム全体のシーン遷移・更新・描画およびロード演出を統括管理するシングルトンクラス。
/// </summary>
class SceneManager {
public:
    /// <summary>make_uniqueからコンストラクタを安全に呼び出すためのパスキー。</summary>
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class SceneManager;
    };

    /// <summary>Passkey Idiom 用の公開コンストラクタ（クラス内部からのみ生成可能）。</summary>
    explicit SceneManager(ConstructorKey) {}

    /// <summary>
    /// シングルトンインスタンスを取得します。
    /// </summary>
    static SceneManager* GetInstance();

    /// <summary>
    /// 更新処理を行います。
    /// </summary>
    void Update();
    void Draw();

    /// <summary>
    /// 次フレームでのシーン切り替えを予約します。
    /// </summary>
    void ChangeScene(const std::string& sceneName);

    /// <summary>
    /// シーン生成に使用するファクトリーを登録します。
    /// </summary>
    void SetFactory(AbstractSceneFactory* factory) { sceneFactory_ = factory; }

    /// <summary>
    /// 直前のシーン名を取得します。
    /// </summary>
    const std::string& GetPreviousSceneName() const { return previousSceneName_; }

    /// <summary>
    /// 遷移演出用に退避した直前シーンを描画・解放します。
    /// </summary>
    void DrawPreviousScene();
    void ClearPreviousScene();

    /// <summary>
    /// ロード状態および遷移先シーンを取得します。
    /// </summary>
    bool IsLoading() const { return isLoading_; }
    BaseScene* GetNextScene() const { return nextScene_.get(); }

private:
    friend struct std::default_delete<SceneManager>;
    ~SceneManager();
    SceneManager(const SceneManager&) = delete;
    SceneManager& operator=(const SceneManager&) = delete;

    static std::unique_ptr<SceneManager> sInstance_;

private:
    // 修正: unique_ptr に変更
    std::unique_ptr<BaseScene> currentScene_;
    std::unique_ptr<BaseScene> nextScene_;
    // 一時退避用の前シーン
    std::unique_ptr<BaseScene> previousScene_;

    // ファクトリーは所有権を持たないので生ポインタ(or weak_ptr)でOK
    AbstractSceneFactory* sceneFactory_ = nullptr;

    // 現在のシーン名と直前のシーン名
    std::string currentSceneName_;
    std::string previousSceneName_;

    // 非同期ロード管理用メンバ
    bool isLoading_ = false;
    float loadProgress_ = 0.0f;
    bool isLoadCompleted_ = false;
};

} // namespace myEngine
