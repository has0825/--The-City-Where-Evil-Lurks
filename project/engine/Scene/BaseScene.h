#pragma once
#include "MathTypes.h"

namespace myEngine {

/// <summary>
/// 各ゲームシーンの共通インターフェースを定義する基底クラス。
/// </summary>
class BaseScene {
public:
    /// <summary>
    /// 仮想デストラクタ。
    /// </summary>
    virtual ~BaseScene() = default;

    /// <summary>
    /// シーンの初期化・終了・更新・描画処理を行います。
    /// </summary>
    virtual void Initialize() = 0;
    virtual void Finalize() = 0;
    virtual void Update() = 0;
    virtual void Draw() = 0;

    /// <summary>
    /// 画面遷移演出でゲーム内プレイヤーモデルと重なるためのターゲット変換情報を取得します。
    /// </summary>
    virtual bool GetTransitionPlayerTarget(
        Matrix4x4& outFighterWorld,
        Matrix4x4& outViewProj,
        Vector3& outCamPos,
        Vector3& outCamForward,
        Vector3& outCamUp,
        Vector3& outFighterPos) const {
        (void)outFighterWorld;
        (void)outViewProj;
        (void)outCamPos;
        (void)outCamForward;
        (void)outCamUp;
        (void)outFighterPos;
        return false;
    }
};

} // namespace myEngine
