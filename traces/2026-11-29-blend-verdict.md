# 2026-11-29 — the blend's CPU verdict deferred, on an estimate; the blend follows 1.0; horde's 4,096 B answered

- **Queue item:** ROADMAP T-007, "Acceptance for the CPU step" criteria 5 and 6; horde's seq 18 (ADR-401). Origin: Arp lead
  session, on the human's polls of 2026-11-29 (D-060, D-061). Revised the same day on a critic's ACCEPT WITH FIXES (M1-M5, L1-L3).
- **What changed:** D-060; ROADMAP's CPU step closed for 1.0 with criteria 5 (idle half) and 6 deferred; `docs/design/state-budget-1.mjs`
  and `docs/design/blend-ab.py` (measurements, not gates); our reply seq 19 (`integrations/hypersaw/reply-state-budget.md`);
  horde's seq 18 notice committed as received; the mailbox index rows for seq 14, 16 and 18; three answered inbound files'
  `status`/`ball` brought to `responded`/HYPERSAW.
- **Why no idle figure:** on 2026-11-06, after horde's PF-3 release, the load was watched for 75 minutes and never met D-041's
  rule (1-minute load under 1.5, 5-minute under 2.0): 2.63 and 2.80 at the end. On 2026-11-29 horde's preview build held a core
  (load about 5). The human ruled the estimate stands for now (D-060).
- **Criterion 6 is NOT met; it is deferred with the idle run.** The x4 straddles 2 % and no peak was measured. What the data
  supports, as an estimate only (`traces/2026-11-05-blend-ab-busy.md`'s ratios, scaled by D-042's idle figures,
  `docs/horde-copy-in.md` "Settings alone"):

  | x4 | median | worst configuration |
  |---|---|---|
  | native, 112-key chord, 16 heavy layers | 1.73 % (1.72 x1.005) | 1.89 % (moving puck, x1.097) |
  | native, B++, 16 heavy layers | 1.88 % (1.79 x1.051) | 2.06 % (4 heavy layers, x1.152) |
  | two-word, 112-key chord, additive reading | 1.92 % (1.91 + 1.72 x0.005) | 2.08 % (puck, + 1.72 x0.097) |
  | two-word, B++, additive reading | 2.00 % (1.91 + 1.79 x0.051) | 2.18 % (4 heavy, + 1.79 x0.152) |
  | two-word, 112-key chord, direct ratio | 2.20 % (1.91 x1.150) | 2.44 % (1.91 x1.277; 2.52 % on the CPU-time idle 1.97 %, the A/B's own clock) |

  - **Only the native 112-key chord clearly fits.** Native B++ fits at the median and is at the line in its worst configuration.
    On the two-word path, which horde's MSVC Windows build uses (MSVC has no `__int128`; horde, 2026-11-06), **both heavy loads
    are at the line**.
  - **Why an additive reading:** the blend's added work uses no 128-bit maths. `drawAlt` (`core/src/core.cpp:2040-2084`) is a
    table look-up and 64x64 cross-multiplies; `resolveBlend`, `roundShares`, `blendCycle` and the look-ahead loop use int64 only;
    `blend.h`, `blend_e.h` and `draw.h` hold no `I128` (confirmed by the critic). The heavy layers keep the per-event `I128` work
    equal to the base's. So the blend adds about the same time on both paths, and the native ratio times the native idle figure
    is that time. The direct two-word ratio disagrees (x1.150 on the 112-key chord), but the same busy data has the two-word base
    faster than native, the reverse of the idle reference, so it cannot separate noise from a code-generation effect. The
    flag-on noise floor on that path (x0.994-1.065 median, up to x1.148) is the size of the effect.
  - **Corrected the same day:** the first version of this trace quoted the two-word add as "+0.02 to +0.22 % x4". That added the
    busy machine's absolute %core differences to idle figures; the busy base ran about 2.2x slower than idle (3.84-3.90 % x4
    against 1.72-1.79 %; the busy figures are from the lead's session printout of the lost data), so it was about twice too large. The table above scales ratios instead. It also called B++ a fit on
    the two-word path, which D-042's 1.91 % for B++ there rules out.
  - **The 2026-11-05 data is lost:** the A/B's per-configuration medians lived in the session's scratch directory, which a
    reboot cleared. `traces/2026-11-05-blend-ab-busy.md`'s table is the record; the driver is recovered as
    `docs/design/blend-ab.py`, which now also prints the additive reading and flags any heavy variant whose event count differs
    from its base (the A/B's premise, critic L1).
  - The Mac's two-word figure is likely pessimistic for Windows: `I128Soft::mul` is portable 32-bit limbs, where MSVC x64 has
    `_mul128`. Not built; a possible fix if the idle run is over.
  - **Peak:** not measured. The tie-heavy case's p99 block is x0.42-0.44 of its base, but it plays few notes, so the worst
    combined step (a 63-tie look-ahead racing 16 layers on the full event load) was never built. Every scenario's slowest single
    call (base 71-81 % of a 192 kHz / 16 block) is preemption on a busy machine, not a figure.
  - **Memory:** `sizeof(Core)` 96,992 B flag off, 152,496 B flag on (+54 KiB, the four corner slots).
  - **Owed before `ARP_BLEND` goes on in a release (D-060):** the idle absolute run on both paths for B++ and the 112-key chord,
    plus a tie-heavy variant on the 112-key load for the peak.
- **horde's 4,096 B (seq 18), measured** with `node docs/design/state-budget-1.mjs .`: Arp's own part (values, absolute, names,
  the blob and a 64-byte preset name; no `origin_id`, `module_version` or `basis`); continuous values at the widest double text;
  enum names at their longest, the rate's from `spec/params.json`'s own list; the widest `/1` step on all 16 steps; bytes of UTF-8:

  | case | bytes | left of 4,096 |
  |---|---|---|
  | no user-pattern blob, 64-byte preset name | 1,317 | 2,779 |
  | `/1` blob, 64-byte names, booleans as 1 (**the A19 figure**) | 3,490 | 606 |
  | `/1` blob, 64-byte names, booleans as `false` | 3,574 | 522 |
  | `/1` blob, 64 quote marks per name (worst printable escaping) | 3,830 | 266 |
  | `/1` blob, 64 control characters per name | **4,278** | **over by 182** |

  With the blend off a corner holds at most one `/1` pattern, every field clamped (SPEC 4.6). **Every printable name fits;** names
  made of C0 control characters (each 6 B once escaped, 7 B escaped twice) do not. Our reply asks horde whether its 64-byte cap
  admits control characters. The first version of this trace said "no save can exceed 4,096 B"; that was wrong (critic M5).
  The capture plant horde asks for belongs to capture, after 1.0.
- **Criterion 7 (staggered per-group flips) stays in 1.0, after the bounds** (D-061, by poll): SPEC §9's four flip groups ship in 1.0
  whether or not the blend does (critic M4). D-060 had moved it after 1.0; the poll that ratified D-060 never asked.
- **Evidence consulted:** `traces/2026-11-05-blend-ab-busy.md`; D-041, D-042, D-055, D-056; horde's seq 18;
  `core/include/arp/int128.h`; `core/src/core.cpp`; `spec/SPEC.md` §4.3, §4.6, §9; `spec/params.json`; the critic's report.
- **Alternatives rejected:** waiting for a quiet machine (no window in 23 days; the figure gates nothing while the switch is
  off); MSVC intrinsics now (cannot be built or measured on this machine).
- **Verify:** `./verify fast` on the committed tree (`.harness/last-verify.json`).
