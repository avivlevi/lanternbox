#!/bin/zsh
# The walking creatures (src/steps.h): every creature, every shape, both colourings, out of build/creatures.pack. usage: tools/moves.sh [program]   about 15 seconds
# Then the same with files that are damaged on purpose: the damage must be seen, and nothing may crash or hang (best with the safe build).
cd "${0:A:h}/.."; B=${1:-${HD_BIN:-./build/hd2d-walk}}; T=$(mktemp -d); [[ -e build/creatures.pack ]] || { echo "moves: no build/creatures.pack, make it with ./build/hd2d --mute --creatures FILE.nds"; exit 1; }
timeout 120 $B --mute --check moves --out $T 2>/dev/null | grep -E "^(creature|moves)"; ok=$pipestatus[1]
python3 - $T <<'P'
import sys,random
d=bytearray(open('build/creatures.pack','rb').read())
for k in range(4):
    random.seed(k);e=bytearray(d)
    for _ in range(60):
        a=random.randrange(16,len(e)-3000);e[a:a+2000]=random.randbytes(2000)
    if k==3:e[80000:90000]=random.randbytes(10000)   # the list of contents too
    open(f'{sys.argv[1]}/{k}.pack','wb').write(e)
P
for k in 0 1 2 3; do (HD_PACK=$T/$k.pack timeout 120 $B --mute --check moves > $T/$k.txt 2>&1; echo "end $?" >> $T/$k.txt) & done; wait
seen=0; for k in 0 1 2 3; do grep -q "^end 1$" $T/$k.txt && grep -q "not whole [1-9]" $T/$k.txt && ! grep -q "ERROR: \|runtime error" $T/$k.txt && seen=$((seen+1)) || tail -3 $T/$k.txt; done
[[ $seen == 4 ]] && echo "           made on purpose, found: yes (4 damaged files, no crash)" || echo "           made on purpose, found: NO, $seen of 4 damaged files"; rm -rf $T; exit $ok
