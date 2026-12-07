#!/usr/bin/env bash
# core_golden.sh - cut the bank-pattern goldens (D-046, T-007): tests/core/goldens/<id>.txt, one per step pattern of spec/bank/starter.json, what the
# SHIPPED core (no ARP_PLANTS) plays for it (tests/core/goldens.cpp). ONLY for a change that is MEANT to move what a bank pattern plays (a ratified
# behaviour or bank change, with its decision recorded): the goldens are a protected path once cut, and a CPU optimisation must never need this.
#   bash tools/core_golden.sh cut [REV]           the bank goldens AND the preset goldens
#   bash tools/core_golden.sh cut presets [REV]   ONLY tests/core/goldens/presets/ (the bank files are never touched, headers included)
# With no REV the core is HEAD's, and core/ must have no uncommitted change, so the commit recorded in each file is the core that made it. With a git REV
# (a commit) the core files of THAT commit are read out with `git show` (read-only; the working tree is not touched) and built from a scratch directory,
# as tools/core_digest.sh does. The generator (tests/core/goldens.cpp, stream_digest.h) comes from the working tree either way.
# A REV must hold core/src/randomize.cpp (first at 4b063ab) for the PRESET goldens: preset_load.h loads presets through its parameter API. A REV without it
# still cuts the bank (the generator is built with -DARP_GOLDENS_BANK_ONLY, which leaves the preset code out); `cut presets` on such a REV fails, naming that.
# It also cuts the factory-preset goldens (D-068): tests/core/goldens/presets/<stem>.txt, one per file of presets/factory/, what the shipped core plays for the
# preset (loaded through tests/core/preset_load.h from `tools/gen_presets.py --flat`) over the renderer's shared phrase; each header also records the sha256 of the
# preset's flat input lines and of its JSON file. Same commit rule, same single writer.
# The check is not here: tools/core_test.sh runs arp_goldens on both int128 paths and diffs it against these files, after its must-fail plants.
#
# Builds with plain c++ (not cmake), absolute paths, -O2, no defines: the goldens are integer-exact and do not depend on the optimisation level.
# Rewrites every file it generates; a committed file whose pattern left the bank is reported, not deleted (deleting is the human's call).
set -uo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cxx="${CXX:-c++}"
[ "${1:-}" = "cut" ] || { echo "usage: bash tools/core_golden.sh cut [presets] [REV]   (rewrites tests/core/goldens/, or with the word presets only tests/core/goldens/presets/, from the core at REV, default HEAD with core/ clean)"; exit 2; }
only_presets=0
if [ "${2:-}" = presets ]; then only_presets=1; shift; fi
rev="${2:-}"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
if [ -n "$rev" ]; then
  commit="$(git -C "$repo" rev-parse --verify "$rev^{commit}" 2>/dev/null)" || { echo "FAIL  core_golden: $rev is not a commit"; exit 1; }
  core="$work/core"
  while read -r f; do
    mkdir -p "$core/$(dirname "${f#core/}")"
    git -C "$repo" show "$commit:$f" >"$core/${f#core/}" || { echo "FAIL  core_golden: cannot read $f at $commit"; exit 1; }
  done < <(git -C "$repo" ls-tree -r --name-only "$commit" core | grep -E '^core/(include/.*\.h|src/(core|randomize)\.cpp)$')
else
  [ -z "$(git -C "$repo" status --porcelain -- core)" ] || { echo "FAIL  core_golden: core/ has uncommitted changes; commit them first, or name a REV, so the recorded commit is the core that cut the goldens"; exit 1; }
  commit="$(git -C "$repo" rev-parse HEAD)"
  core="$repo/core"
fi
[ -f "$core/src/core.cpp" ] && [ -f "$core/include/arp/bank_data.h" ] || { echo "FAIL  core_golden: no core with a bank found in $core"; exit 1; }
have_rnd=0; [ -f "$core/src/randomize.cpp" ] && have_rnd=1
if [ "$have_rnd" = 0 ] && [ "$only_presets" = 1 ]; then echo "FAIL  core_golden: the core at $commit has no core/src/randomize.cpp (first at 4b063ab), which the preset goldens need to load presets; name a later REV"; exit 1; fi
sha() { if command -v shasum >/dev/null 2>&1; then shasum -a 256 "$1" | cut -d' ' -f1; else sha256sum "$1" | cut -d' ' -f1; fi; }
note="# cut from core/ at commit $commit by tools/core_golden.sh cut: core/src/core.cpp sha256 $(sha "$core/src/core.cpp"), core/include/arp/bank_data.h sha256 $(sha "$core/include/arp/bank_data.h"); generator tests/core/goldens.cpp sha256 $(sha "$repo/tests/core/goldens.cpp"), tests/core/stream_digest.h sha256 $(sha "$repo/tests/core/stream_digest.h")"

tests="$repo/tests/core"
# randomize.cpp is linked because preset_load.h (the preset goldens) loads presets through the core's own parameter API, rnd::setParam. A core without it
# (an old REV) gets a bank-only generator, so the bank can still be cut from it.
gen_src=("$tests/goldens.cpp" "$core/src/core.cpp"); gen_def=()
if [ "$have_rnd" = 1 ]; then gen_src+=("$core/src/randomize.cpp"); else gen_def=(-DARP_GOLDENS_BANK_ONLY); fi
"$cxx" -std=c++20 -O2 -DNDEBUG ${gen_def[@]+"${gen_def[@]}"} -Wall -Wextra -I"$core/include" -I"$tests" "${gen_src[@]}" -o "$work/arp_goldens" || { echo "FAIL  core_golden: the generator does not build against core/ at $commit"; exit 1; }
dest="$tests/goldens"
if [ "$only_presets" = 0 ]; then
mkdir -p "$work/out" "$dest"
"$work/arp_goldens" "$work/out" || { echo "FAIL  core_golden: the generator failed"; exit 1; }
n=0
for f in "$work/out"/*.txt; do
  [ -f "$f" ] || continue
  awk -v note="$note" 'NR == 2 { print note } { print }' "$f" >"$dest/$(basename "$f")"
  n=$((n + 1))
done
for f in "$dest"/*.txt; do
  [ -f "$f" ] && [ ! -f "$work/out/$(basename "$f")" ] && echo "NOTE  core_golden: $(basename "$f") is committed but its pattern is no longer in the bank; left in place (tools/core_test.sh will name it)"
done
echo "wrote $n goldens to tests/core/goldens/"
echo "${note#\# }"
fi

# A core without randomize.cpp has no preset generator: the bank above is all it cuts.
if [ "$have_rnd" = 0 ]; then echo "NOTE  core_golden: the core at $commit has no core/src/randomize.cpp, so the preset goldens were not cut"; exit 0; fi
# The factory presets (D-068). The flat input is what the renderer and the preset gate read; each file's header names the sha256 of ITS flat lines and of its JSON.
python3 "$repo/tools/gen_presets.py" --flat >"$work/presets.flat" || { echo "FAIL  core_golden: tools/gen_presets.py --flat failed"; exit 1; }
mkdir -p "$work/pout"
"$work/arp_goldens" --presets "$work/presets.flat" "$work/pout" || { echo "FAIL  core_golden: the preset generator failed (a preset that does not load is a failure)"; exit 1; }
pdest="$dest/presets"
mkdir -p "$pdest"
pn=0
for f in "$work/pout"/*.txt; do
  [ -f "$f" ] || continue
  stem="$(basename "$f" .txt)"
  flat_sha="$(awk -v s="$stem" '$1 == "preset" { on = ($2 == s) } on { print }' "$work/presets.flat" | { if command -v shasum >/dev/null 2>&1; then shasum -a 256; else sha256sum; fi; } | cut -d' ' -f1)"
  pnote="$note; core/src/randomize.cpp sha256 $(sha "$core/src/randomize.cpp"), tests/core/preset_load.h sha256 $(sha "$tests/preset_load.h"), tests/core/preset_phrase.h sha256 $(sha "$tests/preset_phrase.h"); preset input sha256 $flat_sha (its lines of tools/gen_presets.py --flat), presets/factory/$stem.json sha256 $(sha "$repo/presets/factory/$stem.json")"
  awk -v note="$pnote" 'NR == 2 { print note } { print }' "$f" >"$pdest/$stem.txt"
  pn=$((pn + 1))
done
for f in "$pdest"/*.txt; do
  [ -f "$f" ] && [ ! -f "$work/pout/$(basename "$f")" ] && echo "NOTE  core_golden: presets/$(basename "$f") is committed but its preset is no longer in presets/factory; left in place (tools/core_test.sh will name it)"
done
echo "wrote $pn preset goldens to tests/core/goldens/presets/"
