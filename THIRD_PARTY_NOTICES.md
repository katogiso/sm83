# 第三者資料とライセンス

この文書は第三者の資料、ビルド環境、任意の検証データを区別して記録します。以下のライセンスは各対象に適用されます。本プロジェクト独自のRTL、シミュレータ、文書に同じライセンスを付与するものではありません。

## リポジトリに含めた資料

- [gbdev/gb-opcodes](https://github.com/gbdev/gb-opcodes) の [Opcodes.json](https://gbdev.io/gb-opcodes/Opcodes.json) は [CC0 1.0](https://github.com/gbdev/gb-opcodes/blob/master/LICENSE) です。[命令表](docs/sm83.csv)と[仕様書](docs/SM83.html)の命令名、オペランド、長さ、フラグ、T数の基礎データに使用しました。Mサイクルの操作列は本設計で追加しています。
- READMEの[実行画面](docs/images/2048-gb.png)は、[2048-gb](https://github.com/wyattferguson/2048-gb)（© 2025 Wyatt Ferguson、[MIT](docs/licenses/2048-gb.txt)）を本シミュレータで実行して撮影しました。
- [Mooneyeのライセンス原文](docs/licenses/mooneye-test-suite.txt)と[2048-gbのライセンス原文](docs/licenses/2048-gb.txt)を収録しました。各ファイルの対象は下表の外部プロジェクトです。

仕様書第08節には[Pan Docs](https://gbdev.io/pandocs/)、[RGBDS命令リファレンス](https://rgbds.gbdev.io/docs/gbz80.7)、[Game Boy Complete Technical Reference](https://gekkio.fi/files/gb-docs/gbctr.pdf) 等の参照先があります。リンク先の文書自体は同梱していません。

## 任意の検証用ROM

ROMと配布アーカイブはGit管理外の `build/roms/` に取得します。配布物にこのディレクトリを含めないでください。ダウンロード先とハッシュは [tb/rom_files.sh](tb/rom_files.sh) にあります。ハッシュは試験データの同一性確認に使います。

| 対象 | 入手先と確認した条件 |
|---|---|
| Mooneye Test Suite | Joonas Javanainen 氏の [443f6e1 配布版](https://gekkio.fi/files/mooneye-test-suite/mts-20240926-1737-443f6e1/)。[MIT](https://github.com/Gekkio/mooneye-test-suite/blob/443f6e1/LICENSE)。通知原文は取得対象のアーカイブ内の LICENSE から収録。 |
| 2048-gb | Wyatt Ferguson 氏の [2048-gb](https://github.com/wyattferguson/2048-gb)。[MIT](https://github.com/wyattferguson/2048-gb/blob/master/LICENSE)。通知原文は配布元の LICENSE から収録。 |
| Blargg の cpu_instrs.gb、instr_timing.gb | Shay Green 氏のテスト。[配布リポジトリ](https://github.com/retrio/gb-test-roms)、[cpu_instrsの説明](https://github.com/retrio/gb-test-roms/blob/master/cpu_instrs/readme.txt)、[instr_timingの説明](https://github.com/retrio/gb-test-roms/blob/master/instr_timing/readme.txt)で明示的な再配布許諾を確認できませんでした。別途許諾が確認できるまで、ROMやそのアーカイブを転載・同梱しないでください。 |

MITの対象のコピーまたは重要な部分を配布するときは、著作権表示と許諾文を保持してください。別の権利者が持つ素材や商標等の扱いは個別に確認してください。

## ツールとライブラリ

- [Verilator](https://verilator.org/guide/latest/faq.html#will-verilator-output-remain-under-my-own-license-copyright) はRTLからC++モデルを生成します。検証したUbuntu版5.020のパッケージにはArtistic 2.0またはLGPL 3の記載があります。実行形式や生成物の再配布時は、含まれるランタイムやヘッダの条件も確認してください。
- [SDL2](https://www.libsdl.org/license.php) はzlibライセンスです。Linuxのシミュレータは外部のSDL2を使用します。SDLのソースを配布する場合は元の通知を残し、改変版はその旨を明示してください。
- [Gambatte libretro](https://github.com/libretro/gambatte-libretro) は任意の比較用エミュレータです。検証したUbuntu版libretro-gambatteの本体はGPL-2.0で、一部のファイルには別の条件があります。[比較用の独立した実行ファイル](tb/gambatte.cpp)が指定された共有ライブラリを動的に読み込みます。シミュレータ本体はGambatteをリンクしません。コアと比較コードを組み合わせて配布する場合は、GPLとの互換性、対応するソースの提供、各通知を別途確認してください。

## 確認範囲と配布前の注意

2026年12月14日、コミット `7ff418c` までのローカル全参照から到達可能な14コミットを確認しました。当時の追跡対象は55ファイルで、履歴中の異なるファイル内容79件はすべてUTF-8テキストでした。外部のゲーム・テストROM、ブートROM、エミュレータ本体、ライブラリのバイナリ、画面キャプチャの混入は見つかりませんでした。

配布する場合はGitの追跡対象を基に構成してください。作業ディレクトリを丸ごと圧縮すると、Gitが無視しているROM、セーブ、SDKやキャプチャも含まれます。リリース添付物、別の配布先、未追跡ファイルの権利処理は今回の確認範囲外です。由来が明示されていないコードの独自性や、すべての法域での適法性を保証するものではありません。
