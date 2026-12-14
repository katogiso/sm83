# Phase 13 ゲームROM起動・互換性検証

[Wyatt Ferguson 氏の 2048-gb](https://github.com/wyattferguson/2048-gb) を初代DMG通常速度、SKIP_BOOT=1で実行した。32KiBのROM専用カートリッジで、SHA-256 は `46f9ab6a5e9acb81c76e9c2c6526db1ed4e03b4fb6f36c23fb786e31f9659fc5`。試験には公開バイナリをそのまま使い、ROMは同梱しない。READMEの[実行画面](images/2048-gb.png)は `make test-game` で出力した210フレーム目の `build/game.bmp` を最近傍補間で3倍に拡大したもの。

## 実行

```sh
make fetch-game
make test-game
./build/dmg_sim build/roms/2048.gb
```

初回取得にはcurlとネットワークが必要。以降はオフラインで再試験できる。Enterで開始し、矢印で操作、Escで終了する。通常の `make test` は外部ゲームを必要としない。既存の `make test-rom` はPhase 8のCPU試験で、ゲーム試験はCPU、メモリ、Joypad、描画を含むdmgトップを使う。

比較用のlibretro版Gambatteを別途用意した場合は、次のようにコアのパスを指定する。

```sh
make test-game GAMBATTE=/path/to/gambatte_libretro.so
```

## 試験結果

Verilator 5.020、g++ 13.3.0、Ubuntu版libretro-gambatte 0.5.0+git20160522+dfsg1-2.1を使用した。Gambatteを省略した場合も、その出力から得たタイトルと各セルのSHA-256を照合する。

| 判定 | 結果 |
|---|---|
| 60フレーム目のタイトル | Gambatteと全23,040画素一致 |
| 61フレーム目から5フレームStart | 両方とも76フレーム目に5×5の盤面と初期タイル2枚を確認 |
| 左・上・右・下・左・上 | 両方とも6回の移動に合格。SM83で1回、Gambatteで4回合体 |
| X11とSDLダミー出力 | SM83の全210フレーム、4,838,400バイトの階調データと最終BMPが一致 |
| 異常系 | 入力不足時はフレーム番号を報告。入力と出力のパス重複時は上書き前に停止 |

タイトルが最初に一致したのはSM83が9フレーム目、Gambatteが8フレーム目。開始後は初期タイルの位置と値が異なった。原因は未特定で、乱数やフレーム境界の一致は保証しない。移動の検証では各実行の24×24画素のセルを読み取り、直前の盤面を基に、指定方向への詰めと同じ値の合体を独立に計算した。移動後に空きマス1個だけに2または4が追加されることを110、132、150、169、186、210フレーム目に検査した。

## 入力再生

```sh
SDL_VIDEODRIVER=x11 ./build/dmg_sim build/roms/2048.gb --frames 210 \
  --input build/game.keys --video build/x11-game.raw --bmp build/x11-game.bmp
cmp build/game.raw build/x11-game.raw
cmp build/game.bmp build/x11-game.bmp
```

`make test-game` が入力と比較元を生成する。入力は70,224Tごとに1バイト。bit 0から順に右、左、上、下、A、B、Select、Startで、1が押下。再生中は実キーによるゲーム操作を置き換える。出力は各フレーム160×144画素を左上から行順に記録し、1画素1バイト、0が最も明るく3が最も暗い。SDL表示前の論理画面を保存するため、ディスプレイの拡大処理や色補正は比較の対象外。

## 検証範囲

この試験で確認したのは1本の公開ゲームの起動と序盤の操作。実機比較、ゲーム全編、他のカートリッジや商用ゲームの互換性、音声は未検証。Phase 12の固定描画時間などの制約は残る。
