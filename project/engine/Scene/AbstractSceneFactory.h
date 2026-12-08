#pragma once
#include "BaseScene.h"
#include <string>
#include <memory>

namespace myEngine {

/// <summary>
/// シーン生成処理のインターフェースを定義する抽象ファクトリークラス。
/// </summary>
class AbstractSceneFactory {
public:
    /// <summary>
    /// 仮想デストラクタ。
    /// </summary>
    virtual ~AbstractSceneFactory() = default;

    /// <summary>
    /// 指定されたシーン名に対応するシーンインスタンスを生成します。
    /// </summary>
    virtual std::unique_ptr<BaseScene> CreateScene(const std::string& sceneName) = 0;
};

} // namespace myEngine
