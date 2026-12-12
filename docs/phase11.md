# Phase 11 背景描画とシミュレータ

`make sim` 後に `./build/dmg_sim game.gb` を実行する。X11に固定する場合は先頭に `SDL_VIDEODRIVER=x11` を付ける。画面なしでは `./build/dmg_sim game.gb --headless --frames 60 --bmp build/frame.bmp` で60フレーム分の時間を進めて保存できる。

dmg はSM83とメモリ、映像出力を接続する。1走査線456T、154行、うち144行を表示。シミュレータは70,224Tごとに画面を更新する。通常時の速度上限は約59.73fpsで、ホストの性能に依存する。

`make test-screen` では自作ROMをCPUで実行し、スクロールの桁あふれ、タイルデータの符号あり・なし、2種類のマップ、パレットを検証。BMP出力2枚の全46,080画素が一致した。VRAMは組み合わせ読み出しを使う。FPGAのブロックRAM推論は未確認。
