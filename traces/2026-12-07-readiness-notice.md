# 2026-12-07 — the readiness notice to horde (seq 21), and the 1.0 bar page refreshed

- **Queue item:** ROADMAP T-007, the M3 gate's last item ("the readiness notice is filed"). Origin: Arp lead session, 2026-12-07,
  after PRs 51 to 54 merged.
- **What changed:**
  - `integrations/hypersaw/notice-readiness.md` (seq 21): the bar status, what to copy (commit `4fa765c`), CPU and memory, the 13
    factory presets and their sizes (horde's seq 18 item 3), the user-pattern reader and writer, and three questions to horde.
  - `docs/horde-1.0-bar.md` refreshed. The name row (B433) now reads "screened, not cleared", as the human chose by poll.
  - In ROADMAP: the gate's filing place now says our own mailbox (INTEGRATIONS rule zero), and the preset-load test gap is recorded
    for after 1.0.
- **Evidence consulted:**
  - the repo: `docs/horde-copy-in.md` (D-042's idle re-measure), `presets/factory/*.json`, `tools/gen_presets.py`,
    `core/include/arp/user_pattern_text.h`, SPEC §4.6 and §9, `docs/design/state-budget-1.mjs`;
  - horde's earlier messages: seq 10, seq 14, seq 18, and `docs/proposals/note-processor-preset-format.md`.
- **Review:** an independent Opus critic.
  - First pass: ACCEPT WITH FIXES, with three HIGH findings:
    - the CPU figures were stale (superseded by D-042);
    - the 1,000 events/s figure lacked D-042's stated thin margin;
    - the bar's MUST rows were not evidenced (worst-case memory, the stale bar page, the name row).
  - Three MEDIUM findings: the corner count, an open seq 19 question, and the manual page.
  - All were fixed. The re-check returned ACCEPT, and its last three wording points were applied.
- **Verify:** `./verify fast` exit 0 @ c9fd5dd (the notice's final text; this trace commit adds only this file).
