# 2026-11-29 — the blend's CPU verdict, on the estimate; the blend follows 1.0; horde's 4,096 B answered

- **Queue item:** ROADMAP T-007, "Acceptance for the CPU step" criteria 5 and 6; horde's seq 18 (ADR-401). Origin: Arp lead
  session, on the human's polls of 2026-11-29 (D-060).
- **What changed:** D-060; ROADMAP's CPU step closed for 1.0; `docs/design/state-budget-1.mjs` (a measurement, not a gate);
  our reply seq 19 (`integrations/hypersaw/reply-state-budget.md`); horde's seq 18 notice committed as received; the mailbox
  index rows for seq 16 to 19; three answered inbound files' `status`/`ball` brought to `responded`/HYPERSAW.
- **Why no idle figure:** on 2026-11-06, after horde's PF-3 release, the load was watched for 75 minutes and never met D-041's
  rule (1-minute load under 1.5, 5-minute under 2.0): 2.63 and 2.80 at the end. On 2026-11-29 horde's preview build held a core
  (load about 5). The human ruled the estimate stands (D-060).
- **The verdict (criterion 6), an estimate, not a measurement:**
  - **Native int128 path** (macOS, and any clang/GCC build): fits. 16 heavy layers on the 112-key chord add x1.005 median
    (x1.061 worst) to 1.72 % x4 (D-042); B++ x1.05 median.
  - **Two-word path** (horde's MSVC Windows build: MSVC has no `__int128`, horde's seq of 2026-11-06): B++ fits; the 16-layer
    112-key chord is **at the line, about 1.93-2.13 % x4**. Reasoning: the blend's added work uses no 128-bit maths
    (`drawAlt`, `core/src/core.cpp:2040-2084`, is a table look-up and a 64x64 cross-multiply; `blend.h` has no `I128`), and the
    heavy layers keep the event work equal to the base's, so the blend adds about the same time on both paths: 1.91 % (D-042,
    two-word 112-key) plus the native add (+0.02 to +0.22 % x4). The busy A/B showed a larger add on this path (median
    +0.47 % x4), but the same data has the two-word base faster than native, the reverse of the idle reference, so it cannot
    separate noise from a code-generation effect. **Not settled; the idle run is owed before `ARP_BLEND` goes on in a release.**
  - The Mac's two-word figure is pessimistic for Windows: `I128Soft::mul` is portable 32-bit limbs, where MSVC x64 has
    `_mul128`. Not built; a possible fix if the idle run is over.
  - **Peak:** the tie-heavy case's p99 block is x0.42-0.44 of its base, so the capped look-ahead is not the binding cost. Every
    scenario's slowest single call (base 71-81 % of a 192 kHz / 16 block) is preemption on a busy machine, not a figure.
  - **Memory:** `sizeof(Core)` 96,992 B flag off, 152,496 B flag on (+54 KiB, the four corner slots).
- **horde's 4,096 B (seq 18), measured** with `node docs/design/state-budget-1.mjs .` (own part: values, absolute, names and
  the blob; no `origin_id`, `module_version` or `basis`; continuous values at the widest double text; the widest `/1` step on
  all 16 steps; bytes of UTF-8):

  | case | bytes | left of 4,096 |
  |---|---|---|
  | no user-pattern blob | 1,242 | 2,854 |
  | `/1` blob, 13-byte name | 3,364 | 732 |
  | `/1` blob, 64-byte name (horde's cap) | 3,415 | 681 |
  | `/1` blob, 64 quote marks (worst escaping) | 3,607 | 489 |

  With the blend off a corner holds at most one `/1` pattern, every field clamped (SPEC 4.6), so these are upper bounds and no
  save can exceed 4,096 B. The capture plant horde asks for belongs to capture, after 1.0.
- **Evidence consulted:** `traces/2026-11-05-blend-ab-busy.md` and its scratch data; D-041, D-042, D-055, D-056; horde's seq 18;
  `core/include/arp/int128.h`; `spec/SPEC.md` §4.3, §4.6; `spec/params.json`.
- **Alternatives rejected:** waiting for a quiet machine (no window in 23 days; the figure gates nothing while the switch is
  off); MSVC intrinsics now (cannot be built or measured on this machine, and nothing is over yet).
- **Verify:** `./verify fast` on the committed tree (`.harness/last-verify.json`).
