# CPP_Lerp

線形補間（Linear Interpolation、Lerp）の動きを、画面上で確認できるC++のサンプルプログラムです。

解説記事：[線形補間関数とは？計算式・C++実装・ゲーム開発での使い方](https://massie0414.com/index.php/game_production/math/17803/)

![t = 0.35のときの実行画面](docs/lerp-sample-interpolation.png)

## 線形補間の式

```cpp
float Lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}
```

`t = 0` なら `a`、`t = 1` なら `b`、`t = 0.5` ならちょうど中間の値になります。

## 必要な環境

- Windows 10 / 11（x64）
- Visual Studio 2026（「C++によるデスクトップ開発」ワークロード、ツールセット v145）

描画にはWindows標準のGDI+を使っているため、追加のライブラリは不要です。

## ビルドと実行

1. `LerpSample.sln` をVisual Studio 2026で開きます。
2. F5キーを押して実行します。

## 画面の内容

| パネル | 内容 |
|---|---|
| 1. 基本式 | A = 10、B = 30の間を点が動き、計算式の値も変わる |
| 2. 2点の座標 | xに対応するyをグラフに表示し、補間と外挿を色で区別する |
| 3. 移動 | 一定速度の動きと、現在値を開始値にして徐々に近づく動きを比較する |
| 4. UIゲージと色 | 同じtを使って、ゲージの長さと色を変化させる |

## 操作方法

| 操作 | 動作 |
|---|---|
| Space | 一時停止／再生 |
| ←／→、スライダーをドラッグ | tを手動で動かす |
| C | クランプ（tを0～1に制限）のON／OFF |
| R | 最初から |
| Esc | 終了 |

クランプをOFFにすると、tが1を超えたときに、点やゲージが終了値を通り過ぎる様子を確認できます。

![クランプOFF、t = 1.20のときの実行画面](docs/lerp-sample-extrapolation.png)

## ファイル構成

| ファイル | 内容 |
|---|---|
| [LerpSample.sln](LerpSample.sln) | ソリューション |
| [LerpSample/Lerp.h](LerpSample/Lerp.h) | 線形補間、クランプ、2点の座標から求める関数 |
| [LerpSample/main.cpp](LerpSample/main.cpp) | 描画、操作、ウィンドウの処理 |
