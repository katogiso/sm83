# SM83 — 初代ゲームボーイ向けCPUとシミュレータ

初代ゲームボーイ（DMG）の通常速度を対象とした、SystemVerilog製のSM83互換CPUです。CPU単体で命令とバス動作を検証できます。周辺回路を含む構成では、VerilatorでRTLを実行し、SDL2のウィンドウに160×144画素の画面を表示してキーボードで操作できます。

| 起動ロゴ | ゲーム画面 |
|:---:|:---:|
| ![Usogiutokaのドット文字が画面上端から中央まで降りてくる起動アニメーション](docs/images/usogiutoka.gif) | ![2048-gbを6手進めた盤面。スコアは4。](docs/images/2048-gb.png) |

[ゲームを起動する](#公開ゲームで試す) · [CPUデバッガの画面を見る](#cpuレジスタを見る)

ゲーム画面は [2048-gb](https://github.com/wyattferguson/2048-gb)（© 2025 Wyatt Ferguson、[MIT](docs/licenses/2048-gb.txt)）の実行例です。

## ビルド済みのシミュレータを使う

**ゲームの実行にPythonは不要です。** `build/dmg_sim` があれば、SDL2などの実行時ライブラリと、利用権のあるROMを用意してリポジトリ直下から起動します。UbuntuのSDL2実行時パッケージは `libsdl2-2.0-0` です。

```sh
./build/dmg_sim /path/to/game.gb
```

ROM専用とMBC1に対応します。**セーブRAMの内容は終了時に失われます。**

通常起動では「Usogiutoka」のロゴを約2.4秒表示します。すぐにゲームを始めるには `--no-logo` を付けてください。デバッグ起動とフレーム数・ステップ数を指定した実行では自動的に省略します。

## ソースからビルドする

Ubuntu 24.04、Verilator 5.020、g++ 13.3.0で動作を確認しています。実行ファイルはGitに含まれないため、初回はGNU Make、C++17コンパイラ、Verilator、SDL2開発環境を用意し、リポジトリ直下でビルドします。

```sh
sudo apt update
sudo apt install build-essential verilator libsdl2-dev
make sim
```

ビルドとテストを含め、Pythonやpipを実行する必要はありません。Verilatorの生成したC++ファイルを個別にコンパイルします。Ubuntu 24.04のVerilator 5.020パッケージはPython 3に依存するため、aptで導入するとPython 3もインストールされます。

## 公開ゲームで試す

手元にROMがない場合は、別途 [2048-gb](https://github.com/wyattferguson/2048-gb) を取得できます。取得にはcurlとsha256sumを使います。取得後は最後のコマンドだけで起動できます。

```sh
sudo apt install curl coreutils
make fetch-game
./build/dmg_sim build/roms/2048.gb
```

**Enterでゲームを開始し、矢印キーでタイルを動かします。** 画面の初期サイズは640×576です。X11を指定する場合は実行コマンドの先頭に `SDL_VIDEODRIVER=x11` を付けます。

| キー | 操作 |
|---|---|
| 矢印 | 十字キー |
| Z / X | A / B |
| Enter / 右Shift | Start / Select |
| Space | 一時停止・再開 |
| N | 一時停止中に次のフレーム境界まで進める |
| F1 | CPUデバッガを開く・閉じる |
| S | デバッガを表示して一時停止中に次の命令完了まで進める |
| Esc | 終了 |

## CPUレジスタを見る

通常のプレイ中に **F1** を押すと、別ウィンドウにCPUの状態を表示します。リセット直後のPC（0100）から調べる場合は、次のコマンドで一時停止した状態から開始します。

```sh
make sim
./build/dmg_sim build/roms/2048.gb --debug
```

| リセット直後に一時停止 | 2048-gb実行中のHALT待機 |
|:---:|:---:|
| ![デバッガがPAUSEDで停止し、PCは0100、SPはFFFE、IMEは0](docs/images/debugger-reset.png) | ![シミュレータはRUNNING、CPUはHALT待機中。PCは01C6、SPはDFFB、IMEは1](docs/images/debugger.png) |

右の画面では、シミュレータは動作中（RUNNING）で、CPUは割り込みを待っています（HALT）。

**Space** で実行と一時停止を切り替え、**S** で次の命令完了まで、**N** で次のフレーム境界まで進めます。HALT・STOP待機中の **S** は4T進めます。デバッガだけを閉じても一時停止は解除されません。

レジスタは16進数で、AF・BC・DE・HLは上位と下位の8ビットを分けて表示します。Z・N・H・Cはフラグ、IMEは割り込み許可、FRAMEは完了フレーム数、Tはフレーム内の経過クロック数です。実行中はフレームごとに更新します。`--frames` 指定時は自動で実行を開始します。

画面を開かずに10ステップ後のレジスタと累計T数を端末に出力することもできます。

```sh
./build/dmg_sim build/roms/2048.gb --headless --steps 10
```

レジスタの読み出しは [シミュレーション専用トップ](sim/sim_top.sv) で行います。FPGAの合成には従来どおり `rtl/` を使います。[検証記録](docs/phase14.md)も参照してください。

## 検証する

`make check` は命令表の整合性とツールのバージョンを確認します。通常の回帰試験は外部ROMやディスプレイがなくても実行できます。命令表の異常系試験にはシェル、sed、grep、coreutilsを使います。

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

外部ROMには `sudo apt install curl coreutils tar xz-utils diffutils` でツールを用意します。通信するのは取得ターゲットだけです。ROMは `build/roms/` に保存し、SHA-256を照合します。取得前に[第三者資料とライセンス](THIRD_PARTY_NOTICES.md)を確認してください。比較用のGambatteは任意です。[ゲーム互換性試験](docs/phase13.md)に設定方法があります。

Python依存を解消した[移行手順](docs/python-removal.md)と[検証結果](docs/python-migration.md)を参照してください。

### 画面なしで入力を再生する

`make test-game` が生成したキー入力を再生し、最終画面をBMPに保存する例です。

```sh
./build/dmg_sim build/roms/2048.gb --headless --frames 210 \
  --input build/game.keys --bmp build/replay.bmp
```

`--video build/replay.raw` も指定すると、全フレームの階調値を1画素1バイトで記録します。入力再生・映像保存には `--frames` が必要です。`--steps` との併用はできません。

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
| `sim/`、`tb/`（テスト用SystemVerilogを含む）、`Makefile` | [MIT License](LICENSES/MIT.txt) |

独自の文書には現時点で公開ライセンスを指定していません。第三者の命令データ、ツール、ROMにはそれぞれの条件が適用されます。詳細は[第三者資料とライセンス](THIRD_PARTY_NOTICES.md)を参照してください。
