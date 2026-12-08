#pragma once
#include <memory>
#include "Fuga.h"

namespace myEngine {

/// <summary>
/// unique_ptr によるメンバ所有の動作確認用サンプルクラス（Fuga を単独所有する側）。
/// </summary>
class Hoge {
public:
    /// <summary>
    /// コンストラクタで Fuga を生成し、デストラクタで自動解放します。
    /// </summary>
    Hoge();
    ~Hoge();

    /// <summary>
    /// 所有している Fuga を更新します。
    /// </summary>
    void Update();

private:
    std::unique_ptr<Fuga> fuga_;
};

} // namespace myEngine
