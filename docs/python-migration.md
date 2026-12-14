# Python依存の解消と検証記録

## 1. 比較基準

移行前の `4cdf844` をUbuntu 24.04、Verilator 5.020、g++ 13.3.0で実行した。既存のROMを使用し、外部取得なしで `make check`、`make lint`、`make test`、`make test-rom`、Gambatte指定の `make test-game` を検証した。命令表から1行除いた失敗例も保存した。

| 比較対象 | 基準 |
|---|---|
| デコーダ | 512枠 × 16、分岐32経路 |
| CPU | 2,044入力 × CE停止あり・なし、計4,088件 |
| ALU | 9,478,144件と指向8件 |
| 外部CPU試験 | Blargg 2本、Mooneye 10本 |
| 2048 | 210フレーム、両者6手、SM83で1回、Gambatteで4回合体 |

実行ログ、入力ベクトル、デコーダ出力、画面・ROMのSHA-256、比較用の映像と失敗ログはローカルの `build/migration/base/` に保存した。以下は再照合用のSHA-256。

| データ | SHA-256 |
|---|---|
| CPU入力 | `e90b653a49c93456f737c61ed811786706157e90b57c7172ac6c78a15036971e` |
| デコーダ出力 | `a192599596cd75e4d6c7832d4e6a876ed3601a136867b0ef0510bd4d9d5db724` |
| SM83のゲーム映像 | `bce995923ae2064d2436f3cf24cc845cd28616c893dcf84ed7bf26d578e67fbd` |
| Gambatteのゲーム映像 | `99ce3daba42d60f5a397b813f55e776a4a86d819d2cc4eb85fa59eb9a4e93dfd` |

## 2. Verilatorのビルド

全ターゲットから生成Makefileに `VM_PARALLEL_BUILDS=1 PYTHON3=/bin/false` を渡し、C++を個別コンパイルする。Verilator 5.020で全実行ファイルを新規生成し、結合用スクリプトの起動なし、全テストの合格行、デコーダ出力、ROM試験12本の終了時点とレジスタ、画像・映像のハッシュが移行前と一致することを確認した。他のVerilator版は未検証。
