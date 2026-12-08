#pragma once

namespace myEngine {

/// <summary>
/// unique_ptr による所有・自動解放の動作確認用サンプルクラス（Hoge に所有される側）。
/// </summary>
class Fuga {
public:
    /// <summary>
    /// コンストラクタ／デストラクタ（所有者の破棄時に自動で呼ばれる）。
    /// </summary>
    Fuga() = default;
    ~Fuga() = default;

    /// <summary>
    /// 初期化・更新処理を行います。
    /// </summary>
    void Initialize();
    void Update();
};

} // namespace myEngine
