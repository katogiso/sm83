# SM83 — 初代ゲームボーイ向けCPUとシミュレータ

初代ゲームボーイ（DMG）の通常速度を対象とした、SystemVerilog製のSM83互換CPUです。CPU単体で命令とバス動作を検証できます。周辺回路を含む構成では、VerilatorでRTLを実行し、SDL2のウィンドウに160×144画素の画面を表示してキーボードで操作できます。

## ビルドして起動する

Ubuntu 24.04、Verilator 5.020、g++ 13.3.0で動作を確認しています。LinuxでのビルドにはGNU Make、C++17、Python 3、Verilator、SDL2の開発用ファイルが必要です。外部ROMの取得にはcurlを使います。

```sh
sudo apt update
sudo apt install build-essential python3 verilator libsdl2-dev curl
```

リポジトリ直下で次のコマンドを実行します。初回は検証用の公開ゲーム [2048-gb](https://github.com/wyattferguson/2048-gb) を取得します。ゲームのファイルはリポジトリに含めていません。

```sh
make sim
make fetch-game
./build/dmg_sim build/roms/2048.gb
```

**Enterでゲームを開始し、矢印キーでタイルを動かします。** 画面の初期サイズは640×576です。X11を指定する場合は実行コマンドの先頭に `SDL_VIDEODRIVER=x11` を付けます。

手元に利用権のあるROMがあれば、取得手順を省いて `./build/dmg_sim /path/to/game.gb` で起動できます。ROM専用とMBC1に対応します。**セーブRAMの内容は終了時に失われます。**

| キー | 操作 |
|---|---|
| 矢印 | 十字キー |
| Z / X | A / B |
| Enter / 右Shift | Start / Select |
| Space | 一時停止・再開 |
| N | 停止中に1フレーム分（70,224T）進める |
| Esc | 終了 |

## 検証する

`make check` は命令表の整合性とツールのバージョンを確認します。通常の回帰試験は外部ROMやディスプレイがなくても実行できます。

```sh
make check
make lint
make test
```

| 目的 | コマンド |
|---|---|
| CPU単体の全命令、分岐両経路、CE停止を検証 | `make test-cpu` |
| 周辺回路、背景、Window、スプライト、DMAを検証 | `make test-mmu test-screen` |
| Blargg 2本とMooneye 10本を簡易周辺モデルで実行 | `make fetch-roms` 後に `make test-rom` |
| 2048の起動、入力、移動、合体をRTLの周辺回路込みで検証 | `make fetch-game` 後に `make test-game` |

外部ROMは `build/roms/` に保存し、SHA-256を照合します。取得前に[第三者資料とライセンス](THIRD_PARTY_NOTICES.md)を確認してください。比較用のGambatteは任意です。[ゲーム互換性試験](docs/phase13.md)に設定方法があります。

### 画面なしで入力を再生する

`make test-game` が生成したキー入力を再生し、最終画面をBMPに保存する例です。

```sh
./build/dmg_sim build/roms/2048.gb --headless --frames 210 \
  --input build/game.keys --bmp build/replay.bmp
```

`--video build/replay.raw` も指定すると、全フレームの階調値を1画素1バイトで記録します。入力・保存・ヘッドレス実行には `--frames` が必要です。

## 設計を読む

| 入口 | 内容 |
|---|---|
| [仕様書](docs/SM83.html)・[命令表](docs/sm83.csv) | CPUの信号、命令、フラグ、Mサイクルの操作列。HTMLはブラウザで開くと命令を検索できます。 |
| [sm83](rtl/sm83.sv)・[共通型](rtl/sm83_pkg.sv) | CPU単体のトップと型定義。コンパイル時はパッケージを先に読み込みます。 |
| [dmg](rtl/dmg.sv) | CPU、メモリ、タイマー、Joypad、割り込み、映像回路を接続するトップ |
| [sim/](sim/)・[tb/](tb/) | C++のカートリッジと表示処理、参照モデル、テスト |
| [CPU統合](docs/phase7.md)・[ROM試験](docs/phase8.md)・[画面とDMA](docs/phase12.md) | 実行結果、既知の差異、検証範囲 |

CPUは単一の `clk_i` を使い、`ce_t_i` が有効な立ち上がりを1T、4Tを1Mとします。T2で読出要求、T3で取込または書込、T4で状態更新を行う同期メモリ向けの設計です。実機の外部ピン波形とは区別してください。

シミュレータはブートROMをスキップします。音声、CGB専用ROM、実機の可変描画時間や一部のバス競合には未対応です。全ゲームの互換性やFPGA上の動作は未検証です。

## ライセンス

本プロジェクトでは、ハードウェア設計に **CERN-OHL-W-2.0**、シミュレータと検証・ビルド用コードに **MIT License** を適用します。

| 対象 | ライセンス |
|---|---|
| `rtl/` のSystemVerilog設計（CPU・周辺回路） | [CERN Open Hardware Licence Version 2 – Weakly Reciprocal](LICENSES/CERN-OHL-W-2.0.txt) |
| `sim/`、`tb/`（テスト用SystemVerilogを含む）、`Makefile`、`check.py` | [MIT License](LICENSES/MIT.txt) |

独自の文書には現時点で公開ライセンスを指定していません。第三者の命令データ、ツール、ROMにはそれぞれの条件が適用されます。詳細は[第三者資料とライセンス](THIRD_PARTY_NOTICES.md)を参照してください。
