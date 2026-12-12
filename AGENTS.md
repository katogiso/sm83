# 初代DMG向け SM83 CPU
日本語で報告。docs/SM83.html が実装仕様、docs/sm83.csv は命令表。既存成果は仕様と命令表。RTLは未実装。仕様と実機挙動に差があれば明記する。
- 合成可能な SystemVerilog、単一 clk_i と ce_t_i。1M=4T。T2読出要求、T3取込または書込、T4更新は同期BRAM用の独自契約。CE停止中に取引を重複させない。
- BASE CBは入口。CBページの時間は入口込み。条件分岐は両経路を確認。未定義はLOCK。F下位4bitは0。
- Phase 1 は rtl/sm83_pkg.sv、sm83_alu.sv、sm83_daa.sv、tb/の独立したC++参照モデルとVerilatorテスト。make lint と make test を追加。ADD/ADC/SUB/SBC/CPは全入力対とC、DAAは全2048通りを照合。失敗時は再現値を出す。実行できなかった検査を明記。
- 以降はレジスタ、デコーダ、バス、シーケンサ、割り込み、CPU統合の順を想定。命令表のサイクル数照合だけでバス位相や実機互換性を保証しない。
- 各Phaseの完了時に検証を実行し、そのPhaseの実装・テスト・レポートをまとめてGitにコミットする。
