#!/bin/sh
# Only the explicit fetch mode may access the network or install files.
set -eu
action=${1:?expected fetch or verify}
suite=${2:?expected cpu or game}
shift 2
case "$action" in fetch|verify) ;; *) exit 2 ;; esac
root=build/roms
if [ "$action" = fetch ]; then mkdir -p "$root"; fi
tmp=$(mktemp -d build/rom-check.XXXXXXXX)
trap 'rm -f "$tmp/download" "$tmp/member"; rmdir "$tmp"' EXIT

file() {
    dest=$root/$1
    url=$2
    digest=$3
    if [ -f "$dest" ]; then
        printf '%s  %s\n' "$digest" "$dest" | sha256sum -c -
    elif [ "$action" = fetch ]; then
        curl -fsSL --proto '=https' --max-time 60 --retry 3 --retry-all-errors "$url" -o "$tmp/download"
        printf '%s  %s\n' "$digest" "$tmp/download" | sha256sum -c -
        mv "$tmp/download" "$dest"
    else
        echo "$dest missing. Run make $target first." >&2
        exit 1
    fi
}

case "$suite" in
game)
    target=fetch-game
    file 2048.gb https://raw.githubusercontent.com/wyattferguson/2048-gb/master/2048.gb \
        46f9ab6a5e9acb81c76e9c2c6526db1ed4e03b4fb6f36c23fb786e31f9659fc5
    ;;
cpu)
    target=fetch-roms
    blargg=https://raw.githubusercontent.com/retrio/gb-test-roms/master
    file cpu_instrs.gb "$blargg/cpu_instrs/cpu_instrs.gb" \
        8c5e12f41e0ba5bbca796944f92ffe6de28809198682c4332e38d1b3cf56fcf2
    file instr_timing.gb "$blargg/instr_timing/instr_timing.gb" \
        646067b3d6c79fda810e9c3f1cb7c0efd5abb0a7ac06437c54e65720c15d9925
    mts=mts-20240926-1737-443f6e1
    file mts.tar.xz "https://gekkio.fi/files/mooneye-test-suite/$mts/$mts.tar.xz" \
        d9ab11a01351e0eb2dea485237027c4dd66c0528c707d21ff78604157b967837
    if [ "$action" = fetch ]; then mkdir -p "$root/$mts/acceptance"; fi
    for name do
        case "$name" in ''|*[!a-zA-Z0-9_-]*) exit 2 ;; esac
        member=$mts/acceptance/$name.gb
        tar -xJO -f "$root/mts.tar.xz" -- "$member" > "$tmp/member"
        if [ ! -f "$root/$member" ] && [ "$action" = fetch ]; then
            mv "$tmp/member" "$root/$member"
        elif ! cmp "$tmp/member" "$root/$member"; then
            echo "$member missing or differs from pinned archive. Check make $target." >&2
            exit 1
        fi
    done
    ;;
*) exit 2 ;;
esac
