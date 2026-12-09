#pragma once
#include "AbstractSceneFactory.h"
#include <memory>
#include <string>

/// <summary>
/// アプリケーション固有の各シーンを生成する具象ファクトリークラス。
/// </summary>
class SceneFactory : public myEngine::AbstractSceneFactory {
public:
    /// <summary>
    /// 指定されたシーン名に対応する具象シーンを生成します。
    /// </summary>
    std::unique_ptr<myEngine::BaseScene> CreateScene(const std::string& sceneName) override;
};
