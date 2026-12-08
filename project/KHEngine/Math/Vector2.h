#pragma once
#include <cmath>

namespace KHEngine {


class Vector2
{
public:
	float x;
	float y;

	// --- コンストラクタ ---
	Vector2() : x(0), y(0) {}

	/// <summary>
	/// Vector2のコンストラクタ。
	/// </summary>
	/// <param name="x">x</param>
	/// <param name="y">y</param>
	Vector2(float x, float y) : x(x), y(y) {}

	// --- 演算子 ---
	Vector2 operator+(const Vector2& v) const { return { x + v.x, y + v.y }; }

	/// <summary>
	/// 減算／単項マイナス演算子。
	/// </summary>
	/// <param name="v">設定値</param>
	/// <returns>処理結果の戻り値。</returns>
	Vector2 operator-(const Vector2& v) const { return { x - v.x, y - v.y }; }

	/// <summary>
	/// 乗算演算子。
	/// </summary>
	/// <param name="s">s</param>
	/// <returns>処理結果の戻り値。</returns>
	Vector2 operator*(float s) const { return { x * s, y * s }; }

	/// <summary>
	/// 除算演算子。
	/// </summary>
	/// <param name="s">s</param>
	/// <returns>処理結果の戻り値。</returns>
	Vector2 operator/(float s) const { return { x / s, y / s }; }

	/// <summary>
	/// 加算代入演算子。
	/// </summary>
	/// <param name="v">設定値</param>
	/// <returns>処理結果の戻り値。</returns>
	Vector2& operator+=(const Vector2& v)
	{
		x += v.x;
		y += v.y;
		return *this;
	}

	/// <summary>
	/// 減算代入演算子。
	/// </summary>
	/// <param name="v">設定値</param>
	/// <returns>処理結果の戻り値。</returns>
	Vector2& operator-=(const Vector2& v)
	{
		x -= v.x;
		y -= v.y;
		return *this;
	}

	/// <summary>
	/// 乗算代入演算子。
	/// </summary>
	/// <param name="s">s</param>
	/// <returns>処理結果の戻り値。</returns>
	Vector2& operator*=(float s)
	{
		x *= s;
		y *= s;
		return *this;
	}

	/// <summary>
	/// 除算代入演算子。
	/// </summary>
	/// <param name="s">s</param>
	/// <returns>処理結果の戻り値。</returns>
	Vector2& operator/=(float s)
	{
		x /= s;
		y /= s;
		return *this;
	}

	// --- ベクトル演算 ---

	// ベクトルの長さを計算
	float Length() const { return std::sqrt(x * x + y * y); }

	// 正規化
	Vector2 Normalize() const
	{
		float len = Length();
		return len > 0 ? Vector2(x / len, y / len) : Vector2(0, 0);
	}

	// 内積
	static float Dot(const Vector2& a, const Vector2& b) { return a.x * b.x + a.y * b.y; }
};

} // namespace KHEngine
