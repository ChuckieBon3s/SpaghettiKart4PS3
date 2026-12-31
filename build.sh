#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
python3 prepare.py "${UPSTREAM:-upstream}"
python3 fixture.py
gcc -std=gnu11 -DHOST -O2 -Ibuild main.c -lzip -lm -o build/check
build/check
if [[ ${1:-} == test ]];then exit 0;fi
: "${PS3DEV:?Set PS3DEV}"
export PSL1GHT="${PSL1GHT:-$PS3DEV}" PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
P="$PS3DEV/portlibs/ppu"
ppu-gcc -O2 -std=gnu11 -Ibuild -I"$PSL1GHT/ppu/include" -I"$P/include" main.c -L"$PSL1GHT/ppu/lib" -L"$P/lib" -lrsx -lgcm_sys -lio -lsysutil -lsysfs -lzip -lz -lrt -llv2 -lm -o build/view.elf
cid=UP0001-SPKT00001_00-SPAGHETTIKART001
dir=build/pkg
# Never carry private data over from an earlier package.
rm -f "$dir/USRDIR/courses.zip"
mkdir -p "$dir/USRDIR"
if [[ -n "${KART_COURSES:-}" ]]; then
  cp "$KART_COURSES" "$dir/USRDIR/courses.zip"
fi
ppu-strip build/view.elf -o build/core.elf
sprxlinker build/core.elf
make_self_npdrm build/core.elf "$dir/USRDIR/EBOOT.BIN" "$cid"
cp ICON0.PNG "$dir/"
cp build/spaghetti.o2r FONT.txt O2R-NOTICE.txt "$dir/USRDIR/"
sfo --title="SpaghettiKart - Track Probe 0.2" --appid=SPKT00001 -f "$PS3DEV/bin/sfo.xml" "$dir/PARAM.SFO"
pkg --contentid "$cid" "$dir/" SpaghettiKart-PS3-TrackProbe-0.2.pkg
python3 verify.py
