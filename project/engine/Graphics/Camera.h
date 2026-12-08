#pragma once
#include "MathUtil.h"

namespace myEngine {

/// <summary>
/// 透視投影カメラのトランスフォーム管理と、ビュー・プロジェクション・ビルボード行列の計算を行うクラス。
/// </summary>
class Camera {
public:
	/// <summary>
	/// 画面サイズを指定してカメラを生成します。
	/// </summary>
	/// <param name="windowWidth">画面幅（アスペクト比計算用）</param>
	/// <param name="windowHeight">画面高さ（アスペクト比計算用）</param>
	Camera(int windowWidth, int windowHeight);

	/// <summary>
	/// 毎フレーム各種行列を再計算します。
	/// </summary>
	void Update();

	/// <summary>
	/// カメラの座標・回転・視野角・注視ターゲットを設定します。
	/// </summary>
	void SetTranslate(const Vector3& translate) { transform_.translate = translate; }
	void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }
	void SetFov(float fov) { fov_ = fov; }
	void SetTarget(const Vector3* target) { target_ = target; }
	void ClearTarget() { target_ = nullptr; }

	/// <summary>
	/// 計算済みの各種行列およびトランスフォームを取得します。
	/// </summary>
	const Matrix4x4& GetViewProjectionMatrix() const { return viewProjectionMatrix_; }
	const Matrix4x4& GetBillboardMatrix() const { return billboardMatrix_; }
	const Matrix4x4& GetViewMatrix() const { return viewMatrix_; }
	const Matrix4x4& GetProjectionMatrix() const { return projectionMatrix_; }
	const Vector3& GetTranslate() const { return transform_.translate; }
	const Vector3& GetRotate() const { return transform_.rotate; }

	/// <summary>
	/// トランスフォームを参照で取得し、直接操作できるようにします。
	/// </summary>
	EulerTransform& GetTransform() { return transform_; }

private:
	EulerTransform transform_;
	Matrix4x4 viewMatrix_;
	Matrix4x4 projectionMatrix_;
	Matrix4x4 viewProjectionMatrix_;
	Matrix4x4 billboardMatrix_;
	const Vector3* target_ = nullptr; // 注視ターゲットへのポインタ

	float fov_;
	float aspectRatio_;
	float nearClip_;
	float farClip_;
};

} // namespace myEngine
