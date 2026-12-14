# Python依存の解消計画

目標は、シミュレータの実行に加え、クリーンビルド、全テスト、任意のROM取得と比較試験もPythonを実行せずに完了できることです。既存のMakeターゲット、オフライン試験、ROMの検証と失敗時の再現情報を維持します。現時点では調査とビルド方式の比較まで完了しています。

## 現在の依存関係

| 操作 | Pythonを使う箇所 |
|---|---|
| ビルド済みの `dmg_sim` の起動、入力再生、画面保存 | なし。入力ファイルの生成は別工程 |
| `make sim` とVerilatorを使うテストのビルド | Ubuntu版Verilator 5.020の生成Makefileが標準設定で `verilator_includer` を実行 |
| `make lint`、`make test-alu`、`make test-regfile`、`make test-bus`、`make test-sequencer`、`make test-irq`、`make test-mmu`、`make test-display`、`make test-cart` | プロジェクトのPythonスクリプトは使わない。Verilatorによるビルドには上の注意が適用される |
| `make check`（引数なしの `make` も同じ） | `check.py` |
| `make test` に含まれる `test-decoder`、`test-cpu`、`test-screen` | `tb/test_decoder.py`、`tb/cpu_vectors.py`、`tb/test_screen.py` |
| `make fetch-roms`、`make test-rom` | `tb/rom_files.py` |
| `make fetch-game`、`make test-game` | `tb/test_game.py`。Gambatte指定時のみ `tb/gambatte.py` も使用 |

## 先に確認したビルド方法

Ubuntu 24.04のVerilator 5.020では、生成されたC++ファイルを個別にコンパイルすると、結合用のPythonスクリプトを経由せずにビルドできます。新しい作業ディレクトリで次を試しました。

```sh
make -j4 sim VM_PARALLEL_BUILDS=1 PYTHON3=/bin/false
make -j4 test-alu VM_PARALLEL_BUILDS=1 PYTHON3=/bin/false
```

標準ビルドと個別コンパイルで同じ2048の入力を再生し、210フレームの階調データがバイト単位で一致しました。ALUの全数照合9,478,144件も合格しました。

`PYTHON3=/bin/false` で無効になるのはVerilatorのMake変数を通る呼び出しです。直接の `python3` 呼び出しは残ります。また、UbuntuのVerilatorパッケージ自体がPython 3に依存します。Python未導入の環境でも動くことはまだ確認していません。

## 移行順序と合格条件

1. **比較用の結果を残す。** 現行版で `make check`、`make lint`、`make test`、`make test-rom`、`make test-game` を実行し、テスト件数、入力ベクトル、画像とROMのハッシュ、失敗例をGit管理外の作業領域に保存します。外部ROMは取得後にネットワークなしで再試験します。
2. **ビルド経路を切り替える。** 上記の個別コンパイル設定を全Verilatorターゲットで共有します。新しい作業ディレクトリで各実行ファイルを再生成し、標準ビルドとの結果を比較します。Verilatorの版による違いも確認します。
3. **命令表とCPU試験をC++17へ移す。** 引用符内のカンマやCRLFを扱うCSV読み込みを共通化し、`check.py`、`test_decoder.py`、`cpu_vectors.py` の処理を移します。期待値は引き続きCSVと独立参照モデルから求めます。512枠、デコード8,192件、条件分岐32経路、CPU 4,088件を照合し、重複や欠落、M数不一致も検出できることを確認します。
4. **画面試験をC++17へ移す。** `test_screen.py` の自作ROM生成と期待画素計算を移し、SDL2でBMPを読み戻します。背景、Window、スプライト、DMAの全判定を維持し、1画素の差でも座標と期待値を報告できることを確認します。
5. **ROM取得と検証を分離する。** `rom_files.py` と `test_game.py` の取得部分を、curl、sha256sum、tarとxzを使うシェル処理へ移します。ハッシュ確認後に必要なファイルだけ展開します。欠落や改変時は失敗し、テスト側から自動取得しないこと、既存の12本が合格することを確認します。
6. **ゲーム試験と任意の比較処理を移す。** C++17で入力生成、タイトルとセルの照合、移動・合体判定を実装します。Gambatte比較は別の実行ファイルから指定された共有ライブラリを読み込みます。210フレーム、Start、6手、合体を両実装で確認します。乱数による盤面の差を許容し、各実行の直前の盤面から判定します。
7. **旧コードを撤去する。** 各段階で旧版との一致を確認してから7本のPythonスクリプトとMakefileの参照を削除します。READMEの依存関係とライセンス対象、第三者通知、テスト手順も更新します。

## 最終確認

Pythonを含まない隔離環境に対応版のVerilatorを用意し、生成物のない状態から手順1の全コマンド、`make sim`、両方の取得ターゲット、Gambatte指定時の試験を実行します。実行ログで絶対パスを含むPython起動がないことも確認します。Ubuntu標準パッケージの導入時にPythonが入る場合、その制約をREADMEに残します。
