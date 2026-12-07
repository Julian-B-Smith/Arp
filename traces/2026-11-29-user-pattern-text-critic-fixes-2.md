# user-pattern-text-critic-fixes-2 — the critic's second round on cc05dfe (M-a, M-b, L-a..L-c)

- **Queue item:** ROADMAP "The user pattern's text in the core (D-065)". Follows `traces/2026-11-29-user-pattern-text-critic-fixes.md` (not edited).
- **M-a:** cutName was not idempotent (a cut ending on whitespace was not trimmed again). Both the core's `cutName` (shared `trimmedEnd`) and the lab's `cutName`
  (`.trimEnd()` after the orphan drop) now trim after the cut. Names 59 'a' + " b", 58 'a' + " " + emoji, 58 'a' + "  b" are in UT5's odd names (13 now) and in the
  known names; the known file is regenerated (351 cases, 290 readable, 61 refused); `user_pattern_known.mjs` checks the lab's cutName(cutName(x)) === cutName(x) over 11 names.
- **M-b:** `guarded`'s try/catch is under `#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(_CPPUNWIND)`; `tools/core_test.sh` compiles every listed
  translation unit with `-fno-exceptions -Wall -Wextra -Werror` from the copy-in tree (both plain and blend runs); the copy-in doc sentence is corrected.
- **L-a:** the copy-in doc states the writer's name canonicalisation. **L-b:** the Export name-line pin now includes the `$("libExport")` handler line before it
  (the same name line also appears in Save). **L-c:** the header says bad_alloc is caught on the READ path only.
- **Evidence consulted:** the critic's list as relayed; user_pattern_text.cpp cutName; lab cutName; tools/core_test.sh copy-in section.
- **Alternatives rejected:** none considered beyond the brief.
- **Verify:** `ARP_JOBS=4 nice -n 10 ./verify fast` on the committed tree containing this file; the result and hash are `.harness/last-verify.json`, quoted in the hand-back.
- **Open questions:** the SPEC-silent choices of the previous trace remain open.
