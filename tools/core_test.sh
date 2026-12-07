#!/usr/bin/env bash
# core_test.sh - build and run the C++ core suite (ROADMAP T-003, M1a).
#   bash tools/core_test.sh          configure + build + run every test binary
#   bash tools/core_test.sh build    configure + build only (tools/core_params_check.py uses this)
#   bash tools/core_test.sh copyin-table   print the file table of docs/horde-copy-in.md for the current core/ (paste it in when core/ changes on purpose)
#   bash tools/core_test.sh blend    the same, for the core built with the compile-time flag ARP_BLEND (docs/design/morph-blend.md, D-056): a second tree (build/blend),
#                                    the flag-on suite (tests/core/test_blend.cpp) on top of the whole existing one, the digests and goldens again (a flag-on core with
#                                    no set must still play the committed bytes), and the copy-in files built with the flag. The flag defaults OFF, so the plain run is the shipped core.
# Besides the suite and the copy-in list it checks the benchmark stream digest (M3b, D-030: the shipped core's output over the benchmark's scenarios,
# against tests/core/stream_digest_bench.txt); the suite's own digest check (tests/core/stream_digest.txt) runs inside arp_tests. Regenerate both with
# tools/core_digest.sh, and only for a change that is meant to move the output.
#
# Command Line Tools only on this Mac: Unix Makefiles, never Xcode/Ninja. Every path is ABSOLUTE
# because the shell's cwd is not reliable (a relative `cmake --build` builds nothing and exits 0).
# Release build, warnings are errors (-Wall -Wextra); ARP_WERROR=0 downgrades them while debugging.
# Prints the suite's own PASS/FAIL lines; exits nonzero if the build or any binary fails.
set -uo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
blend=0
if [ "${1:-}" = blend ]; then blend=1; shift; fi
build="$repo/build/core"
cmake_flags=(-DARP_BLEND=OFF)   # explicit: a stale cache from a blend configure must never let the shipped-core gate test the flag-on build
copy_defs=()
if [ "$blend" = 1 ]; then build="$repo/build/blend"; cmake_flags=(-DARP_BLEND=ON); copy_defs=(-DARP_BLEND=1); fi
werror="${ARP_WERROR:-1}"
jobs="${ARP_JOBS:-4}"   # at most 4: the machine is shared (ARP_JOBS overrides)

# (A `echo "$x" | grep -q ...` under `pipefail` is a race: grep -q exits at the first match, echo's write can then hit a closed pipe, and the pipeline reads
# FALSE although the line matched. It made a plant read "not named alone" and the copy-in audit "missing from the list" on a loaded machine, so those tests
# use here-strings.)
# ---- the copy-in list (M3a, D-015): docs/horde-copy-in.md names exactly the files horde copies into its tree ----
# Rows look like:  | `core/include/arp/types.h` | <64 hex sha256> |   core/CMakeLists.txt is the one file under core/ that is NOT copied (horde brings its own build).
sha256_of() { if command -v shasum >/dev/null 2>&1; then shasum -a 256 "$1" | cut -d' ' -f1; else sha256sum "$1" | cut -d' ' -f1; fi; }
copyin_rows() { sed -n -E 's/^\| `(core\/[^`]+)` \| ([0-9a-f]{64}) \|.*$/\1 \2/p' "$1"; }
copyin_table() {
  (cd "$repo" && find core -type f ! -name CMakeLists.txt | LC_ALL=C sort) | while read -r f; do echo "| \`$f\` | $(sha256_of "$repo/$f") |"; done
}
# copyin_audit <doc> : 0 when every listed file exists with its listed hash and no file under core/ is missing from the list; prints one FAIL line per problem.
copyin_audit() {
  local doc="$1" bad=0 path want got listed
  listed="$(copyin_rows "$doc" | cut -d' ' -f1 | LC_ALL=C sort)"
  if [ -z "$listed" ]; then echo "FAIL  copy-in: no file rows found in $doc"; return 1; fi
  while read -r path want; do
    if [ ! -f "$repo/$path" ]; then echo "FAIL  copy-in: $path is listed but does not exist"; bad=1; continue; fi
    got="$(sha256_of "$repo/$path")"
    [ "$got" = "$want" ] || { echo "FAIL  copy-in: stale hash for $path (listed ${want:0:12}..., actual ${got:0:12}...)"; bad=1; }
  done < <(copyin_rows "$doc")
  while read -r path; do
    grep -qxF "$path" <<<"$listed" || { echo "FAIL  copy-in: $path is under core/ but missing from the list"; bad=1; }
  done < <(cd "$repo" && find core -type f ! -name CMakeLists.txt | LC_ALL=C sort)
  return "$bad"
}
# copyin_build <doc> [omit-path] : copy EXACTLY the listed files (minus the omitted one) into a scratch tree and build + run the shipped-library
# smoke from them alone. Nothing of the repo's core/ is on the include path, so a header the list forgot cannot be found by accident.
# No defines (ARP_PLANTS must not exist in horde's build; only the blend run adds ARP_BLEND=1), the C++ standard library only, no extra link flags. Output goes to $copy_log.
copyin_build() {
  local doc="$1" omit="${2:-}" path want opt="-O1"
  rm -rf "$copy_dir/tree" && mkdir -p "$copy_dir/tree"
  while read -r path want; do
    [ "$path" = "$omit" ] && continue
    mkdir -p "$copy_dir/tree/$(dirname "$path")" && cp "$repo/$path" "$copy_dir/tree/$path"
  done < <(copyin_rows "$doc")
  [ -n "$omit" ] && opt="-O0"
  "$cxx" -std=c++20 $opt ${copy_defs[@]+"${copy_defs[@]}"} -Wall -Wextra -Werror -I"$copy_dir/tree/core/include" "$copy_dir/tree"/core/src/*.cpp "$repo/tests/core/shipped_smoke.cpp" -o "$copy_dir/smoke" >"$copy_log" 2>&1 || return 1
  "$copy_dir/smoke" >>"$copy_log" 2>&1
}

[ "${1:-}" = "copyin-table" ] && { copyin_table; exit 0; }

log="$(mktemp)"
trap 'rm -f "$log"' EXIT

if ! cmake -S "$repo/core" -B "$build" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release ${cmake_flags[@]+"${cmake_flags[@]}"} \
      -DARP_WERROR="$([ "$werror" = 1 ] && echo ON || echo OFF)" >"$log" 2>&1; then
  cat "$log"; echo "FAIL  core_test: cmake configure failed"; exit 1
fi
if ! cmake --build "$build" -j"$jobs" >"$log" 2>&1; then
  cat "$log"; echo "FAIL  core_test: build failed"; exit 1
fi
if grep -E "warning:" "$log" >/dev/null 2>&1; then
  cat "$log"; echo "FAIL  core_test: the build printed warnings"; exit 1
fi
echo "PASS  core_test: built (Release, -Wall -Wextra, warnings clean$([ "$blend" = 1 ] && echo ', ARP_BLEND=ON'))"

# Must-fail builds (LOW-B): the core refuses to compile under -ffast-math / -ffinite-math-only, where the NaN / inf checks on
# the host's floats could be optimised away. The control compiles the same file WITHOUT the flag and must succeed, so a
# refusal is proven to come from the flag and not from some other breakage.
cxx="${CXX:-c++}"
guard_log="$(mktemp)"
copy_dir="$(mktemp -d)"
copy_log="$copy_dir/build.log"
trap 'rm -rf "$log" "$guard_log" "$copy_dir"' EXIT
guard_rc=0
if [ "$blend" = 1 ]; then
  :   # the IEEE-semantics guard does not depend on the flag: the plain run proves it
elif "$cxx" -std=c++20 -I"$repo/core/include" -fsyntax-only "$repo/core/src/core.cpp" >"$guard_log" 2>&1; then
  echo "PASS  guard control: core.cpp compiles without a math flag"
else
  cat "$guard_log"; echo "FAIL  guard control: core.cpp does not compile even without a math flag"; guard_rc=1
fi
for flag in -ffast-math -ffinite-math-only; do
  [ "$blend" = 1 ] && break
  if "$cxx" -std=c++20 $flag -I"$repo/core/include" -fsyntax-only "$repo/core/src/core.cpp" >"$guard_log" 2>&1; then
    echo "FAIL  guard: core.cpp compiled under $flag (it must be refused)"; guard_rc=1
  elif grep -q "IEEE semantics" "$guard_log"; then
    echo "PASS  guard: core.cpp is refused under $flag (the #error fired)"
  else
    cat "$guard_log"; echo "FAIL  guard: core.cpp failed under $flag but not with the IEEE-semantics #error"; guard_rc=1
  fi
done
[ "$guard_rc" = 0 ] || exit 1
[ "${1:-}" = "build" ] && exit 0

rc=0
for t in arp_tests arp_tests_fallback arp_shipped_smoke; do
  echo "== $t"
  if ! "$build/$t"; then echo "FAIL  core_test: $t exited nonzero"; rc=1; fi
done

# The benchmark stream digest (M3b, D-030): the SHIPPED core's whole output over the benchmark's scenarios x rates x block sizes, hashed (every event
# field, step record and counter), against tests/core/stream_digest_bench.txt, generated from the pre-optimisation core. Both int128 paths must match
# the one file. The plant comes first: the same run with ONE field of ONE event changed in what is hashed (never in the core) must differ.
# Run twice: the M3 corpus (cut from 0ef0903) and the scenarios that use note randomness (D-036: stream_digest_random_bench.txt, cut from ed943b2, the first core with randomness,
# before it was optimised; left out of the first file because 0ef0903 cannot hold them).
digest_rc=0
bench_digest_check() {   # <file> <digest flag> <perturb flag> <what the file holds>
  local file="$1" dflag="$2" pflag="$3" what="$4" bin
  grep -v '^#' "$file" >"$copy_dir/bench.want"
  for bin in arp_bench arp_bench_soft; do
    "$build/$bin" "$pflag" 2>/dev/null | grep -v '^#' >"$copy_dir/bench.got"
    if [ -s "$copy_dir/bench.got" ] && ! cmp -s "$copy_dir/bench.want" "$copy_dir/bench.got"; then
      echo "PASS  bench digest plant ($bin, $dflag): one field of one event changed is caught ($(diff "$copy_dir/bench.want" "$copy_dir/bench.got" | grep -c '^>') of $(wc -l <"$copy_dir/bench.want" | tr -d ' ') configurations differ)"
    else
      echo "FAIL  bench digest plant ($bin, $dflag): a perturbed event was NOT caught"; digest_rc=1
    fi
    "$build/$bin" "$dflag" 2>/dev/null | grep -v '^#' >"$copy_dir/bench.got"
    if [ -s "$copy_dir/bench.got" ] && cmp -s "$copy_dir/bench.want" "$copy_dir/bench.got"; then
      echo "PASS  bench digest ($bin, $dflag): $(wc -l <"$copy_dir/bench.want" | tr -d ' ') configurations ($what) hash to the committed digest"
    else
      diff "$copy_dir/bench.want" "$copy_dir/bench.got" | head -6 | cut -c1-220
      echo "FAIL  bench digest ($bin, $dflag): the shipped core's output differs from ${file#$repo/}"; digest_rc=1
    fi
  done
}
bench_digest_check "$repo/tests/core/stream_digest_bench.txt" --digest --digest-perturb "settings-only scenarios x 4 rates x 5 block sizes, 2 s each; the heavy input scenarios x 3 rate / block pairs, 1 s each, cut from 0ef0903"
bench_digest_check "$repo/tests/core/stream_digest_random_bench.txt" --digest-random --digest-random-perturb "the note-randomness scenarios, cut from ed943b2"
[ "$digest_rc" = 0 ] || rc=1

# The bank-pattern goldens (D-046): tests/core/goldens/<id>.txt, one per step pattern of spec/bank/starter.json, what the SHIPPED core plays for it
# (tests/core/goldens.cpp), cut by tools/core_golden.sh with the commit in each file's header. Both int128 paths must reproduce every file ('#' lines aside).
# The factory-preset goldens (D-068) are checked by the SAME machinery (golden_suite below): tests/core/goldens/presets/<stem>.txt, one per file of
# presets/factory/, from `arp_goldens --presets <tools/gen_presets.py --flat>`; their header also records the sha256 of the preset input.
# Each detector is preceded by its must-fail plants: one event of ONE pattern/preset perturbed in what is hashed and printed (never in the core) must name that
# file and no other - for every one in turn; and a committed set with one run line edited, one ev line edited, one file missing, or one provenance line missing must be named.
golden_dir="$repo/tests/core/goldens"
golden_rc=0
gwork="$copy_dir/goldens"
mkdir -p "$gwork"
golden_ids="$(python3 -c 'import json, sys; print("\n".join(p["id"] for p in json.load(open(sys.argv[1]))["patterns"]))' "$repo/spec/bank/starter.json" | LC_ALL=C sort)"
preset_ids="$(cd "$repo/presets/factory" && for f in *.json; do [ -f "$f" ] && echo "${f%.json}"; done | LC_ALL=C sort)"
python3 "$repo/tools/gen_presets.py" --flat >"$gwork/presets.flat" || { echo "FAIL  golden preset: tools/gen_presets.py --flat failed"; golden_rc=1; }
ids_in() { (cd "$1" && for f in *.txt; do [ -f "$f" ] && echo "${f%.txt}"; done) | LC_ALL=C sort; }
# golden_compare <committed dir> <generated dir> <ids> <tag> <noun> <source> <header regex> <extra header regex, or empty> : 0 when the committed set is exactly <ids>, each file carries its cut
# commit (and <header regex>), and each matches the generated file outside '#' lines; else one FAIL line per problem, naming the file under <tag>.
golden_compare() {
  local want="$1" got="$2" ids="$3" tag="$4" noun="$5" src="$6" hdr="$7" extra="$8" bad=0 id d
  [ "$(ids_in "$got")" = "$ids" ] || { echo "FAIL  $tag: the generator wrote [$(ids_in "$got" | tr '\n' ' ')], $src has [$(echo "$ids" | tr '\n' ' ')]"; bad=1; }
  while read -r id; do
    [ -f "$want/$id.txt" ] || { echo "FAIL  $tag $id: no committed golden for this $noun"; bad=1; continue; }
    if ! grep -qE "$hdr" "$want/$id.txt"; then echo "FAIL  $tag $id: the header does not record the commit it was cut from"; bad=1
    elif [ -n "$extra" ] && ! grep -qE "$extra" "$want/$id.txt"; then echo "FAIL  $tag $id: the header does not record the sha256 of the preset input"; bad=1; fi
    [ -f "$got/$id.txt" ] || continue
    if ! cmp -s <(grep -v '^#' "$want/$id.txt") <(grep -v '^#' "$got/$id.txt"); then
      d="$(diff <(grep -v '^#' "$want/$id.txt") <(grep -v '^#' "$got/$id.txt"))"
      echo "FAIL  $tag $id: $(echo "$d" | grep -c '^>') line(s) differ from the committed golden; first: $(echo "$d" | grep -m1 '^<' | cut -c1-150) -> $(echo "$d" | grep -m1 '^>' | cut -c1-150)"; bad=1
    fi
  done <<<"$ids"
  for id in $(ids_in "$want"); do grep -qxF "$id" <<<"$ids" || { echo "FAIL  $tag $id: committed, but $id is not a $noun of $src"; bad=1; }; done
  return "$bad"
}
# with_header <dir> : the files of <dir> with a provenance line after the first, so a generated set can stand in for a committed one
with_header() { local f; for f in "$1"/*.txt; do awk 'NR == 2 { print "# cut from core/ at commit 0000000000000000000000000000000000000000 preset input sha256 0000000000000000000000000000000000000000000000000000000000000000 (a plant reference)" } { print }' "$f" >"$f.h" && mv "$f.h" "$f"; done; }
# golden_suite <name> <committed dir> <ids> <tag> <noun> <plural> <source> <header regex> <extra header regex or empty> <runs summary> -- <generator args before OUTDIR / --perturb>...
# The plants, then the check of the committed set against both int128 paths.
golden_suite() {
  local name="$1" cdir="$2" ids="$3" tag="$4" noun="$5" plural="$6" src="$7" hdr="$8" extra="$9" runs="${10}" gw="$gwork/$1" id bin n mid plant out want
  shift 11
  local gen=("$@")   # (expanded as ${gen[@]+...} everywhere: macOS bash 3.2 treats an empty array as unset under set -u) what follows `--`: the generator's arguments up to (not including) --perturb / OUTDIR
  mkdir -p "$gw/clean" "$gw/ref"
  if "$build/arp_goldens" ${gen[@]+"${gen[@]}"} "$gw/clean" && cp "$gw/clean"/*.txt "$gw/ref"/; then with_header "$gw/ref"; else echo "FAIL  $tag: arp_goldens did not run"; golden_rc=1; fi
  # plant 1: one event of one file perturbed, for each in turn: the check must name exactly that file
  local named_ok=0 named_n=0 named_bad=""
  while read -r id; do
    named_n=$((named_n + 1))
    rm -rf "$gw/p" && mkdir -p "$gw/p" && "$build/arp_goldens" ${gen[@]+"${gen[@]}"} --perturb "$id" "$gw/p" >/dev/null 2>&1
    out="$(golden_compare "$gw/ref" "$gw/p" "$ids" "$tag" "$noun" "$src" "$hdr" "$extra" 2>&1)"
    if [ "$(echo "$out" | grep -c '^FAIL')" = 1 ] && grep -q "^FAIL  $tag $id: " <<<"$out"; then named_ok=$((named_ok + 1)); else named_bad="$named_bad $id"; fi
  done <<<"$ids"
  if [ "$named_n" -gt 0 ] && [ "$named_ok" = "$named_n" ] && golden_compare "$gw/ref" "$gw/clean" "$ids" "$tag" "$noun" "$src" "$hdr" "$extra" >/dev/null; then
    echo "PASS  $tag plant: one event of one $noun changed is named under that $noun alone, for each of the $named_n $plural (and the unperturbed run matches itself)"
  else
    echo "FAIL  $tag plant: a perturbed $noun was not named alone (missed:$named_bad)"; golden_rc=1
  fi
  # plants 2-5: the committed set with one run line edited / one excerpt (ev) line edited / one file missing / one provenance line missing
  mid="$(echo "$ids" | sed -n "$(( (named_n + 1) / 2 ))p")"
  local plants="edit edit-ev missing header"
  [ -z "$extra" ] || plants="$plants header-input"
  for plant in $plants; do
    rm -rf "$gw/m" && mkdir -p "$gw/m" && cp "$cdir"/*.txt "$gw/m"/ 2>/dev/null
    case "$plant" in
      edit) awk '!done && /^run / { sub(/events-hash=./, "events-hash=x"); done = 1 } { print }' "$cdir/$mid.txt" >"$gw/m/$mid.txt"; want="^FAIL  $tag $mid: 1 line" ;;
      edit-ev) awk '!done && /^ev / { sub(/ vel=[0-9]+/, " vel=999"); done = 1 } { print }' "$cdir/$mid.txt" >"$gw/m/$mid.txt"; want="^FAIL  $tag $mid: 1 line" ;;
      missing) rm -f "$gw/m/$mid.txt"; want="^FAIL  $tag $mid: no committed golden" ;;
      header) grep -v '^# cut from core/' "$cdir/$mid.txt" >"$gw/m/$mid.txt"; want="^FAIL  $tag $mid: the header does not record the commit" ;;
      header-input) sed -E '/^# cut from core\// s/ preset input sha256 [0-9a-f]{64}//' "$cdir/$mid.txt" >"$gw/m/$mid.txt"; want="^FAIL  $tag $mid: the header does not record the sha256 of the preset input" ;;
    esac
    out="$(golden_compare "$gw/m" "$gw/clean" "$ids" "$tag" "$noun" "$src" "$hdr" "$extra" 2>&1)"
    if [ "$(echo "$out" | grep -c '^FAIL')" = 1 ] && grep -q "$want" <<<"$out"; then
      echo "PASS  $tag plant ($plant): $(echo "$out" | sed 's/^FAIL  //' | cut -c1-160)"
    else
      echo "FAIL  $tag plant ($plant): not named alone (got: $(echo "$out" | head -2 | tr '\n' ' ' | cut -c1-200))"; golden_rc=1
    fi
  done
  for bin in arp_goldens arp_goldens_soft; do
    rm -rf "$gw/$bin" && mkdir -p "$gw/$bin"
    if "$build/$bin" ${gen[@]+"${gen[@]}"} "$gw/$bin" && golden_compare "$cdir" "$gw/$bin" "$ids" "$tag" "$noun" "$src" "$hdr" "$extra"; then
      echo "PASS  ${tag}s ($bin): $(echo "$ids" | wc -l | tr -d ' ') $plural x $(grep -c '^run ' "$gw/$bin/$mid.txt") runs ($runs) and an event excerpt each match ${cdir#$repo/}/ (cut from $(sed -n -E 's/^# cut from core\/ at commit ([0-9a-f]{10}).*/\1/p' "$cdir/$mid.txt"))"
    else
      echo "FAIL  ${tag}s ($bin): the shipped core's output differs from ${cdir#$repo/}/ (a deliberate change needs tools/core_golden.sh cut and its decision)"; golden_rc=1
    fi
  done
}
golden_suite goldens "$golden_dir" "$golden_ids" golden "bank pattern" "bank patterns" "spec/bank/starter.json" '^# cut from core/ at commit [0-9a-f]{40} ' "" \
  "3 orders x 3 rates x 2 block sizes, and a swung pair" --
golden_suite preset-goldens "$golden_dir/presets" "$preset_ids" "golden preset" "factory preset" "factory presets" "presets/factory" \
  '^# cut from core/ at commit [0-9a-f]{40} ' '^# cut from core/ at commit [0-9a-f]{40} .*preset input sha256 [0-9a-f]{64} ' "3 rates x 2 block sizes" -- --presets "$gwork/presets.flat"
[ "$golden_rc" = 0 ] || rc=1

# The user pattern's text (D-065): the committed known answers (tests/core/user_pattern_known.txt, which arp_tests reproduces with the core's reader and writer)
# must be what the LAB's own reader and writer say today; the tool proves each of its detectors on a plant first. Node is needed (verify's lab smoke needs it
# too), and a missing node is RED, never a skip. Plain run only: the blend run's suite compares the same file.
if [ "$blend" = 0 ]; then
  if ! command -v node >/dev/null 2>&1; then
    echo "FAIL  user-pattern known answers: node not found"; rc=1
  elif node "$repo/tools/user_pattern_known.mjs" >"$copy_log" 2>&1; then
    sed 's/^  //' "$copy_log"
  else
    cat "$copy_log"; echo "FAIL  user-pattern known answers: the committed file is not what the lab says (tools/user_pattern_known.mjs)"; rc=1
  fi
fi

# The race's exponential table is GENERATED (design morph-blend.md, section 8): the committed header must be what the generator writes. Part of the blend run.
if [ "$blend" = 1 ]; then
  if python3 -I "$repo/tools/gen_blend_table.py" --check >"$copy_log" 2>&1; then
    echo "PASS  $(cat "$copy_log")"
  else
    cat "$copy_log"; rc=1
  fi
fi

# The copy-in list (docs/horde-copy-in.md): the file list audited, then the listed files alone built into the shipped-library smoke.
# Each detector is preceded by its must-fail plant (the project charter): a plant that does NOT fire is itself a FAIL.
copy_doc="$repo/docs/horde-copy-in.md"
copy_rc=0
mut="$copy_dir/mutated.md"
first_row="$(copyin_rows "$copy_doc" | head -1 | cut -d' ' -f1)"
grep -vF "\`$first_row\`" "$copy_doc" >"$mut"
if copyin_audit "$mut" >"$copy_log" 2>&1 && ! grep -q "missing from the list" "$copy_log"; then
  echo "FAIL  copy-in plant: a list without $first_row passed the audit"; copy_rc=1
else
  echo "PASS  copy-in plant: dropping $first_row from the list is caught ($(grep -m1 "missing from the list" "$copy_log" | sed 's/^FAIL  //'))"
fi
first_hash="$(copyin_rows "$copy_doc" | head -1 | cut -d' ' -f2)"
sed "s/$first_hash/$(printf '%s' "$first_hash" | tr '0123456789abcdef' '123456789abcdef0')/" "$copy_doc" >"$mut"
if copyin_audit "$mut" >"$copy_log" 2>&1 || ! grep -q "stale hash" "$copy_log"; then
  echo "FAIL  copy-in plant: a stale hash passed the audit"; copy_rc=1
else
  echo "PASS  copy-in plant: a stale hash is caught ($(grep -m1 "stale hash" "$copy_log" | sed 's/^FAIL  //'))"
fi
if copyin_audit "$copy_doc"; then
  echo "PASS  copy-in: $(copyin_rows "$copy_doc" | wc -l | tr -d ' ') listed files exist with their listed hashes and nothing under core/ (bar CMakeLists.txt) is missing from the list"
else
  copy_rc=1
fi
omitted=0; omit_fail=0; omit_example=""
# blend_e.h is read only under ARP_BLEND (blend.h includes it inside the flag), so the plain run cannot need it and the blend run checks THAT file alone
# (every other file is needed by both, and the plain run has already omitted each of them).
flag_gated="core/include/arp/blend_e.h"
while read -r path want; do
  if [ "$blend" = 0 ] && [ "$path" = "$flag_gated" ]; then continue; fi
  if [ "$blend" = 1 ] && [ "$path" != "$flag_gated" ]; then continue; fi
  omitted=$((omitted + 1))
  if copyin_build "$copy_doc" "$path"; then
    echo "FAIL  copy-in plant: the build still succeeded without $path"; copy_rc=1
  else
    omit_fail=$((omit_fail + 1))
    [ -n "$omit_example" ] || omit_example="without $path: $(grep -m1 -E "error|undefined|not found" "$copy_log" | sed "s|$copy_dir/tree/||g" | cut -c1-150)"
  fi
done < <(copyin_rows "$copy_doc")
if [ "$omitted" -gt 0 ] && [ "$omit_fail" = "$omitted" ]; then
  echo "PASS  copy-in plant: omitting any one of the $omitted listed files$([ "$blend" = 1 ] && echo ' needed only with ARP_BLEND') breaks the build (e.g. $omit_example)"
else
  echo "FAIL  copy-in plant: only $omit_fail of $omitted single-file omissions broke the build"; copy_rc=1
fi
if copyin_build "$copy_doc"; then
  echo "PASS  copy-in: the listed files alone (C++20, standard library only, no defines$([ "$blend" = 1 ] && echo ' but ARP_BLEND=1'), -Wall -Wextra -Werror) build and run the shipped-library smoke: $(grep -m1 "shipped library" "$copy_log")"
else
  cat "$copy_log"; echo "FAIL  copy-in: the listed files do not build the shipped-library smoke on their own"; copy_rc=1
fi
# The core must also build with exceptions off (hosts do that): the one try/catch (readUserPattern's bad_alloc guard) is compiled out there. The control is the
# build above; this one adds -fno-exceptions to the same listed files and must succeed.
noexc_bad=0
: >"$copy_log"
for f in "$copy_dir/tree"/core/src/*.cpp; do
  "$cxx" -std=c++20 -O1 -fno-exceptions ${copy_defs[@]+"${copy_defs[@]}"} -Wall -Wextra -Werror -I"$copy_dir/tree/core/include" -c "$f" -o "$copy_dir/noexc.o" >>"$copy_log" 2>&1 || noexc_bad=1
done
if [ "$noexc_bad" = 0 ]; then
  echo "PASS  copy-in: the listed translation units compile with -fno-exceptions (-Wall -Wextra -Werror)"
else
  cat "$copy_log"; echo "FAIL  copy-in: the listed files do not compile with -fno-exceptions"; copy_rc=1
fi
# Plant: an unguarded try under the same flags must NOT compile, or the check above would pass whatever the guard did (a compiler that
# ignored -fno-exceptions, or flags that never reached it).
printf 'int f(){ try { return 1; } catch (...) { return 0; } }\n' >"$copy_dir/noexc_plant.cpp"
if "$cxx" -std=c++20 -O1 -fno-exceptions -Wall -Wextra -Werror -c "$copy_dir/noexc_plant.cpp" -o "$copy_dir/noexc_plant.o" >/dev/null 2>&1; then
  echo "FAIL  copy-in plant: an unguarded try compiled under -fno-exceptions, so that check cannot fail"; copy_rc=1
else
  echo "PASS  copy-in plant: an unguarded try is refused under -fno-exceptions (the check above has teeth)"
fi
[ "$copy_rc" = 0 ] || rc=1

[ "$rc" = 0 ] && echo "PASS  core_test: all binaries green" || echo "FAIL  core_test: see FAIL lines above"
exit "$rc"
