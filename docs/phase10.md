# Phase 10 メモリマップと周辺回路

dmg_mmu はT2のアドレスに対しT3用の読出値を保持する。WRAMとエコー、HRAM、VRAM、OAM、IF/IE、Joypad、DIV/TIMA/TMA/TAC、内部クロックのシリアル転送を実装。未対応I/OはFFを返す。STOP時に分周器をクリアし、選択したキーの押下で復帰要求を出す。

`make test-mmu` でメモリ端点、CE停止、ミラー、キー行、タイマーオーバーフローから4T後の再読込、ackと同時の再要求、シリアル完了を確認。`make test-cart` でMBC1のROMとRAM切替を確認。両方合格した。

カートリッジはC++側でROM専用とMBC1に対応する。RAMの永続保存、通信相手、外部クロック、音声、CGB専用ROMは対象外。
