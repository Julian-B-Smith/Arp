# user-pattern-text-critic-fixes — the critic's M1-M4 and LOW fixes on 13a911f, and D-067 (the lab's reader as strict as SPEC 4.6)

- **Queue item:** ROADMAP "The user pattern's text in the core (D-065)" (criterion 3 as amended by D-067). Follows `traces/2026-11-29-user-pattern-text.md` (not edited).
- **Why:** D-067: the lab's reader coerced JavaScript-style where SPEC 4.6 and the core do not; the critic also found the lab's name cut could write a lone
  surrogate the core refuses (M1), and the restated lab lines were unpinned (M3).
- **Changes:**
  - D-067/M2: lab `normPick` accepts numbers 1-8 and the four names only; `_userFill`'s `num` accepts JSON numbers only (Math.round + clamp kept), new `bool`
    accepts true/false only; strings, arrays, objects, null read as the field's default. `tools/lab_smoke.mjs`'s U1 check updated (the string "7" is now order, the number 7 is 7).
    UT4 a/b removed; they are known cases (`pick-"3"`, `wrong-types-step`, `wrong-types-top`, `wrong-type-length-array`).
  - M1: lab `cutName` (trim, slice 60, drop an orphaned high surrogate) at the three name sites (normalizePattern, Save, Export). The core's writer now trims and cuts
    the name with the reader's function (and repairs invalid UTF-8 first), so write(read(write(p,n))) == write(p,n) for every n (UT5, 10 odd names). Known cases
    `name-emoji-over` (59 a + emoji + x), `name-emoji-over-end`, `name-emoji-30`, `name-emoji-31`. The harness exports with the Export button's own `cutName(name) || "My pattern"`.
  - M3: `tools/user_pattern_known.mjs` pins the exact lab source lines it restates (loadPattern's two fill lines, the Export name line, the Blob/stringify line); a change throws.
  - M4: plants `noBomSkip`, `splitSurrogatePair`, `acceptLoneSurrogate` with UT2 rule checks; lone high, lone low, high + non-low escape, high + high + low, trailing high are all refused.
  - L1 `kMaxString` deleted (the 64 KiB cap bounds strings). L2 refusal reasons cut on a UTF-8 boundary (`headOf`). L3 header/doc fixes (write(read(x)) only with `saved` empty,
    UT5 message, `<cstddef>` and `<new>` in the copy-in header list, trailing NUL refused and BOM skipped noted). L6 `core_digest.sh` regex. L7 `std::bad_alloc` -> refusal (documented;
    unreachable with exceptions off). L8 the known file also carries `export-of:<id>` for every file/random/name case: the lab and the core each READ the canonical (writer) form, identically.
- **Known file now:** 347 cases, 286 readable (the lab's Export bytes reproduced by the core), 61 refused. Was 287 / 226 / 61.
- **Evidence consulted:** the critic's list as relayed, D-067, lab/arp-lab.html (normPick, _userFill, name sites, editor pick select, which writes numbers), tools/lab_smoke.mjs U1.
- **Alternatives rejected:** re-trimming only in the writer's reader-side (no: the lab Export cuts the already-cut name again, the harness must too); keeping kMaxString latched (deleted per brief).
- **Silent-SPEC choices still open (for a ruling; SPEC unchanged):** a text with no `steps[]` is refused; `length` present but not a number is 1, absent is the step count; names trimmed with
  JavaScript's whitespace set, cut to 60 UTF-16 units; numbers rounded half up (Math.round) before clamping (SPEC says "clamp", not how a fraction rounds) - recorded as L4.
- **Verify:** see below, appended at the end of the run.

- **Verify result:** `ARP_JOBS=4 nice -n 10 ./verify fast` on the committed tree 9cc4c58: exit 0; `.harness/last-verify.json` = `{"target":"fast","exit":0,"git":"9cc4c58","ts":"2026-11-29T20:52:43Z","tree":"b81bdc70e78ec46172f9f60ef95be3406b205a91","tree_start":"","gates":[]}`. The commit after it adds only this line to this trace.
