# Python依存の解消手順

7段階の移行を完了しました。[検証記録](python-migration.md)には各段階の比較結果と検証環境を記載しています。

| 手順 | 実施内容 | 確認方法 |
|---|---|---|
| 1 | 旧版の入力、映像、ハッシュと失敗例を保存 | `make check lint test test-rom test-game` |
| 2 | Verilatorの生成したC++を個別にコンパイル | 新規ビルドでシミュレータとテストの出力を比較 |
| 3 | CSV検査、デコード照合、CPU入力生成を [opcodes.cpp](../tb/opcodes.cpp) に移行 | `make test-table test-decoder test-cpu` |
| 4 | ROM生成と画素検査を [test_screen.cpp](../tb/test_screen.cpp) に移行 | `make test-screen` と1画素の改変試験 |
| 5 | [rom_files.sh](../tb/rom_files.sh) で取得と検証を分離 | `make fetch-roms fetch-game` 後にオフラインで試験。欠落と改変も検査 |
| 6 | [ゲーム試験](../tb/test_game.cpp) と [Gambatte比較](../tb/gambatte.cpp) をC++17に移行 | `make test-game` をコア指定あり・なしで実行 |
| 7 | 旧スクリプト7本を削除し、手順と第三者通知を更新 | Python実行ファイルのない環境でクリーンビルドと全試験を実行し、起動履歴を確認 |

現在のセットアップと実行方法は [README](../README.md) を参照してください。
