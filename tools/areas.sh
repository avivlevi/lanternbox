#!/bin/zsh
# builds a saved position inside every early area, in parallel (test data only, stays in build/)
cd "${0:A:h}/.."; pids=()
for a in "route1|3.19.255" "viridian|3.1.0" "viridian_mart|5.3.0" "center|5.4.0" "viridian_house|5.0.0" "school|5.2.0" "route22|3.41.0" "route2|3.20.0" "gatehouse|15.0.0" "forest|1.0.0" "pewter|3.2.0" "museum|6.0.0" "gym|6.2.0" "pewter_house|6.4.0" "route3|3.21.255" "cave|1.39.0"; do
  f=("${(@s:|:)a}"); ( ./build/probe rom/game.gba shots/probe/a_$f[1] 0 "T$f[2] B8 _60" build/town.state build/$f[1].state > build/a_$f[1].log 2>&1; echo "$f[1]: $(grep -E 'jump' build/a_$f[1].log) $(grep '^f=' build/a_$f[1].log | tail -1 | grep -oE 'pos=.* vmap=[0-9x]+')" ) & pids+=$!
  (( ${#pids} == 6 )) && { wait $pids; pids=() }
done; (( ${#pids} )) && wait $pids
