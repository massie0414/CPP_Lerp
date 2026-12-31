#pragma once

// 線形補間 : A + (B - A) * t
//   t = 0 なら a、t = 1 なら b、t = 0.5 なら中間の値になる。
//   t が 0～1 の範囲外でも計算できる（外挿）。
inline float Lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

// t を 0～1 に制限する。範囲外に出したくない場合は Lerp の前に呼ぶ。
inline float Clamp01(float t)
{
    if (t < 0.0f) return 0.0f;
    if (t > 1.0f) return 1.0f;
    return t;
}

// 2点 (x1, y1)、(x2, y2) を通る直線上で、x に対応する y を求める。
//   x1 と x2 は異なる値であること（同じだと 0 除算になる）。
inline float LerpFromPoints(float x1, float y1, float x2, float y2, float x)
{
    const float t = (x - x1) / (x2 - x1);
    return Lerp(y1, y2, t);
}
