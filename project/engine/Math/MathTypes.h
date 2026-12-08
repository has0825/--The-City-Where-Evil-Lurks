#pragma once

namespace myEngine {

/// <summary>2次元ベクトル構造体。</summary>
struct Vector2 {
	float x, y;
};
/// <summary>3次元ベクトル構造体。</summary>
struct Vector3 {
	float x, y, z;
};
/// <summary>4次元ベクトル構造体。</summary>
struct Vector4 {
	float x, y, z, w;
};
/// <summary>3x3行列構造体。</summary>
struct Matrix3x3 {
	float m[3][3];
};
/// <summary>4x4行列構造体。</summary>
struct Matrix4x4 {
	float m[4][4];
};

/// <summary>回転を表すクォータニオン構造体。</summary>
struct Quaternion {
	float x, y, z, w;
};

/// <summary>オイラー角による拡大縮小・回転・平行移動を表すトランスフォーム構造体。</summary>
struct EulerTransform {
	Vector3 scale;
	Vector3 rotate;
	Vector3 translate;
};

/// <summary>クォータニオンによる拡大縮小・回転・平行移動を表すトランスフォーム構造体。</summary>
struct QuaternionTransform {
	Vector3 scale;
	Quaternion rotate;
	Vector3 translate;
};

} // namespace myEngine
