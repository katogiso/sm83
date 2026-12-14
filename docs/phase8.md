# Phase 8 ROM互換性試験

初代DMG通常速度、SKIP_BOOT=1、CE常時有効、Verilator 5.020、g++ 13.3.0 で実行した。ヘッダ014Dに従って起動時のFを選択した。最終結果は **12本中12本合格**。通常の `make check`、`make lint`、`make test` も合格した。

## 再現手順

リポジトリ直下で実行する。外部ROMはGit管理外の build/roms に置く。初回取得にはcurlとネットワークが必要で、以後はオフラインで再試験できる。

```sh
make fetch-roms
make test-rom
```

[Blargg 配布元](https://github.com/retrio/gb-test-roms) の cpu_instrs と instr_timing、および [Mooneye 443f6e1](https://gekkio.fi/files/mooneye-test-suite/mts-20240926-1737-443f6e1/) を使用。tb/rom_files.sh に取得先とSHA-256を固定し、実行前に照合する。

| ファイル | SHA-256 |
|---|---|
| cpu_instrs.gb | `8c5e12f41e0ba5bbca796944f92ffe6de28809198682c4332e38d1b3cf56fcf2` |
| instr_timing.gb | `646067b3d6c79fda810e9c3f1cb7c0efd5abb0a7ac06437c54e65720c15d9925` |
| mts-20240926-1737-443f6e1.tar.xz | `d9ab11a01351e0eb2dea485237027c4dd66c0528c707d21ff78604157b967837` |

## 実測結果

Blarggはシリアル出力のPassed、MooneyeはLD B,Bのフェッチ時にBC=0305、DE=080D、HL=1522であることを合格条件とした。T列はリセット解除後の判定時点を示すゼロ始まりのシミュレーションカウンタ。

| ROM | 結果 | T |
|---|---|---:|
| cpu_instrs | 01〜11 全てok、Passed | 224317834 |
| instr_timing | Passed | 2690502 |
| ei_sequence | 合格 | 732149 |
| ei_timing | 合格 | 732173 |
| rapid_di_ei | 合格 | 732781 |
| di_timing-GS | 合格 | 1069473 |
| halt_ime0_ei | 合格 | 718385 |
| halt_ime0_nointr_timing | 合格 | 1013053 |
| halt_ime1_timing | 合格 | 731813 |
| halt_ime1_timing2-GS | 合格 | 1294573 |
| intr_timing | 合格 | 732177 |
| reti_intr_timing | 合格 | 732477 |

## 初回不一致と修正

- cpu_instrs の03でT=13576988、PC=C304にてSTOPに入った。周辺モデルがFF4Dを00として返し、速度切替処理が実行されていた。DMGで未実装のKEY1はFFを返すようにした。
- halt_ime0_nointr_timing、halt_ime1_timing2-GS、intr_timing は初回BC=DE=HL=4242で失敗した。intr_timing の2回目のDIV読み出しでは、PC=020F、T=617で分周カウンタが255の時点の値00を返していた。T2でアドレスを受理し、そのエッジの更新後のDIVをT3に渡すようにした。これで境界の値は01となる。
- 上記修正は試験用の周辺モデルに限定した。CPU RTLとROMは変更していない。

## 適用範囲

tb/rom.cpp はROMバンク、メモリ、IE/IF、タイマ、シリアル、走査線とVBlankを試験に必要な範囲で扱う簡易モデル。PPU描画、DMA競合、実ブート、STOP復帰、実機の外部波形、FPGA合成・タイミング解析はこの試験の対象外。Mooneyeの全スイートは実行していない。特にinterrupts/ie_pushは受付途中のキャンセルを伴うため、仕様書第05節の対象外。Phase 1で報告したHALTバグのM数の不整合はPhase 7の指向試験で確認した。
