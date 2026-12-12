# Phase 12 DMG画面とOAM DMA

## 起動

Verilator、C++17、Python 3、SDL2開発環境が必要。Ubuntuではlibsdl2-devを使用できる。リポジトリ直下で以下を実行する。

```sh
make sim
make fetch-roms
SDL_VIDEODRIVER=x11 ./build/dmg_sim build/roms/instr_timing.gb
```

手元のROMを使う場合は `./build/dmg_sim game.gb` で起動する。ROM専用とMBC1に対応する。セーブRAMは終了すると消える。矢印は方向、ZはA、XはB、右ShiftはSelect、EnterはStart。Spaceで一時停止、停止中のNで70,224T進め、Escで終了する。

```sh
./build/dmg_sim build/roms/instr_timing.gb --headless --frames 60 --bmp build/lcd.bmp
```

表示は完成した160×144画素を4倍に拡大する。BMPは元の160×144画素で保存する。フレーム数指定時は実時間の速度制限を外す。

## 実装と検証

- `rtl/dmg_video.sv` は背景、Window、8×8と8×16のスプライトを合成する。WY一致を保持し、実際にWindowを描いた行だけ行番号を進める。各行の先頭10個をOAM順で選択し、透明色を除いてXの小さい順、同じXならOAM順で優先する。[Pan Docs のLCD仕様](https://bgb.bircd.org/pandocs.htm)を参照した。
- `make test-screen` は自作ROMを実行し、背景、Window、パレット、左右上下反転、透明色、背景との優先順位、行制限、8×16とDMA結果をBMPで照合する。DMA試験ではCPUがHRAMに転送ルーチンを書き、WRAMからOAMへコピーし、指定した位置の8×8画素だけが点灯することを確認した。
- `make test-mmu` はSTAT割り込みの立ち上がり、LY/LYC、VBlank、モード別VRAM/OAM制限、DMA中のHRAMアクセス、CE停止、640Tの転送、途中再開を確認した。
- Blargg instr_timing.gb をX11とヘッドレスで各60フレーム実行してPassed表示を確認した。両方のフレームバッファから保存したBMPが一致した。SHA-256 は `56c4f2ac166110c433a3166e173781043c960f1a2cb7ce7a38f1b7bd996adb3c`。
- `make test-rom` はPhase 8の独立したCPU回帰試験。新しい映像回路を含む試験とは別に実行する。

## 精度の範囲

可視行ではMode 2を80T、Mode 3を172T、Mode 0を204Tに固定した。実機のピクセルFIFO、スプライトやスクロールによるMode 3の伸長、特殊なWXやLYの境界挙動、STAT書込時のグリッチは再現していない。DMAはFF46書込後に4Tごとに1バイトを転送し、CPUはHRAMとDMA再起動以外を制限する。開始遅延、競合時のバス値、OAM破壊の再現は対象外。全ゲーム互換性、実機波形、FPGA合成、Waylandは未検証。音声は未実装。
