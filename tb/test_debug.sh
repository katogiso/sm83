#!/bin/sh
set -eu
rom=build/debug-test.gb
# Insert a short program at the post-boot PC in an otherwise blank cartridge.
program() {
    dd if=/dev/zero of="$rom" bs=32768 count=1 status=none
    printf '%b' "$1" | dd of="$rom" bs=1 seek=256 conv=notrunc status=none
}
check() {
    actual=$(build/dmg_sim "$rom" --headless --steps "$1")
    if [ "$actual" != "$2" ]; then
        printf 'FAIL steps=%s\nexpected %s\nactual   %s\n' "$1" "$2" "$actual" >&2
        exit 1
    fi
}
# LD A,FF / ADD A,01 / LD BC,1234 / CB 00 (RLC B) / HALT
program '\076\377\306\001\001\064\022\313\000\166'
check 1 'PC=0102 SP=FFFE AF=FF80 BC=0013 DE=00D8 HL=014D IME=0 HALT=0 STOP=0 T=8'
check 2 'PC=0104 SP=FFFE AF=00B0 BC=0013 DE=00D8 HL=014D IME=0 HALT=0 STOP=0 T=16'
check 4 'PC=0109 SP=FFFE AF=0000 BC=2434 DE=00D8 HL=014D IME=0 HALT=0 STOP=0 T=36'
check 6 'PC=010A SP=FFFE AF=0000 BC=2434 DE=00D8 HL=014D IME=0 HALT=1 STOP=0 T=44'
# NOP followed by JR -2, with the final jump crossing the frame boundary.
program '\000\030\376'
check 5853 'PC=0101 SP=FFFE AF=0180 BC=0013 DE=00D8 HL=014D IME=0 HALT=0 STOP=0 T=70228'
echo 'PASS debugger registers, flags, CB, HALT and frame crossing'
