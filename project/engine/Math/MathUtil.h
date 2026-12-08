#pragma once
#include "MathTypes.h"
#include <cmath>

namespace myEngine {

/// <summary>
/// 4x4 単位行列を生成します。
/// </summary>
Matrix4x4 MakeIdentity4x4();

/// <summary>
/// 拡大縮小行列を生成します。
/// </summary>
Matrix4x4 Matrix4x4MakeScaleMatrix(const Vector3& s);
Matrix4x4 MakeScaleMatrix(const Vector3& s);

/// <summary>
/// X / Y / Z 軸回りの回転行列を生成します。
/// </summary>
Matrix4x4 MakeRotateXMatrix(float radian);
Matrix4x4 MakeRotateYMatrix(float radian);
Matrix4x4 MakeRotateZMatrix(float radian);

/// <summary>
/// 平行移動行列を生成します。
/// </summary>
Matrix4x4 MakeTranslateMatrix(const Vector3& tlanslate);

/// <summary>
/// 行列同士、またはベクトルと行列の積を計算します。
/// </summary>
Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2);
Vector4 Multiply(const Vector4& v, const Matrix4x4& m);

/// <summary>
/// 拡縮・回転（オイラー角またはクォータニオン）・平行移動からアフィン変換行列を生成します。
/// </summary>
Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate);
Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Quaternion& rotate, const Vector3& translate);

/// <summary>
/// 逆行列を計算します。
/// </summary>
Matrix4x4 Inverse(const Matrix4x4& m);

/// <summary>
/// 透視投影行列を生成します。
/// </summary>
Matrix4x4 MakePerspectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip);

/// <summary>
/// 正射影行列を生成します。
/// </summary>
Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip);

/// <summary>
/// ベクトルを正規化します。
/// </summary>
Vector3 Normalize(const Vector3& v);

/// <summary>
/// 2つのベクトルの外積を計算します。
/// </summary>
Vector3 Cross(const Vector3& v1, const Vector3& v2);

/// <summary>
/// ベクトルの線形補間、クォータニオンの球面線形補間を行います。
/// </summary>
Vector3 Lerp(const Vector3& v1, const Vector3& v2, float t);
Quaternion Slerp(const Quaternion& q0, const Quaternion& q1, float t);

/// <summary>
/// クォータニオンから回転行列を生成します。
/// </summary>
Matrix4x4 MakeRotateMatrixFromQuaternion(const Quaternion& q);

/// <summary>
/// 転置行列を計算します。
/// </summary>
Matrix4x4 Transpose(const Matrix4x4& m);

} // namespace myEngine
