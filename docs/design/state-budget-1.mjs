// Scratch measurement (not a gate): Arp's OWN part of one corner, as horde's seq 18 (ADR-401) counts it, for 1.0 (blend off, D-060).
// Usage: node docs/design/state-budget-1.mjs <repo>
// Counted: values, absolute, names and the blob, as Arp writes them, plus the name a module's state carries (seq 18 ruling 1: "the
// macros, labels and name they carry"; Arp declares no macros or labels, so the name is a 64-byte preset name, horde's cap).
// Left out (horde's, seq 18 ruling 1): origin_id, module_version, basis, the wrapper keys.
// Every figure is BYTES of UTF-8 (Buffer.byteLength), not string length: a name may be non-ASCII, and the budget is bytes.
// Assumptions, stated because horde's writer is not written yet (seq 18: "integers are stored as integers" is a plan, not a ruling):
//   booleans are read both ways, as 1 and as `false` (the longer spelling); continuous values take the widest double text.
import { readFileSync } from "node:fs";
const S = JSON.parse(readFileSync(process.argv[2] + "/spec/params.json", "utf8")), P = S.params;
const BUDGET = 4096;
const isEnum = p => p.type === "enum" || Array.isArray(p.values) || typeof p.values === "string";
// The longest shortest-round-trip JSON double: 17 significant digits in fixed notation just above 1e-7 (JS switches to exponent form below it).
// A real setting rarely needs it; it is the ceiling "full float width" can reach.
const widestFloat = p => (p.min ?? 0) < 0 ? -0.0000012345678901234567 : 0.0000012345678901234567;
const longest = xs => xs.map(String).reduce((x, y) => y.length > x.length ? y : x);
// rate's names come from the spec's own division list (the writer writes the name, not an alias); pattern's from the bank ids.
const bankIds = JSON.parse(readFileSync(process.argv[2] + "/spec/bank/starter.json", "utf8")).patterns.map(b => b.id).concat(["user", "none"]);
const longestName = p => p.key === "rate" ? longest(S.rate.map(r => r.name)) : p.key === "pattern" ? longest(bankIds)
  : longest(Array.isArray(p.values) ? p.values : [p.default]);
const ownState = boolsAsWords => { const o = { values: {}, absolute: {}, names: {} };
  for (const p of P) { const k = "arp." + p.key, hi = p.max ?? p.default, lo = p.min ?? 0;
    if (p.kind === "continuous") o.values[k] = widestFloat(p);
    else if (isEnum(p)) o.names[k] = longestName(p);
    else if (typeof p.default === "boolean") o.absolute[k] = boolsAsWords ? false : 1;
    else o.absolute[k] = p.key === "seed" ? 4294967295 : (String(lo).length > String(hi).length ? lo : hi); }
  return o; };
// The widest /1 step (SPEC 4.3, 4.6): every field written out, each at its longest legal text. `false` outspells `true`; `"chord"` ties `"order"`.
const wideStep = { on: false, tie: false, vel: 200, gate: 200, step: -8, prob: 100, ratchet: 4, trig: 8, pick: "chord" };
const blob1 = name => JSON.stringify({ format: "arp-user-pattern/1", name, length: 16, step_size: -48, step_unit: "semitones", steps: Array(16).fill(wideStep) });
const bytes = s => Buffer.byteLength(s, "utf8");
const part = (o, patName, presetName) => bytes(JSON.stringify({ name: presetName, ...o, blobs: patName == null ? {} : { "arp.userPattern": blob1(patName) } }));
const ints = ownState(false), words = ownState(true);
console.log(`keys: ${Object.keys(ints.values).length} continuous (values), ${Object.keys(ints.absolute).length} absolute, ${Object.keys(ints.names).length} names; budget ${BUDGET} B per corner (ADR-401)`);
const N = "N".repeat(64);
// U+0001 is the costliest single byte to escape: \u0001 (6 B) in the blob's text, \\u0001 (7 B) once that text is a string in the record.
const C = "\u0001".repeat(64);
const cases = [
  ["no user-pattern blob, 64-byte preset name", part(ints, null, N)],
  ["/1 blob, 64-byte names, booleans as 1 (A19)", part(ints, N, N)],
  ["/1 blob, 64-byte names, booleans as false", part(words, N, N)],
  // The worst PRINTABLE text: a quote or backslash costs 2 B in one string, 4 B once the blob is a string in the record.
  ["/1 blob, 64 quote marks per name, booleans false", part(words, '"'.repeat(64), '"'.repeat(64))],
  ["/1 blob, 64 control chars per name, booleans false", part(words, C, C)],
];
for (const [name, b] of cases) console.log(`${name.padEnd(52)} ${String(b).padStart(5)} B   left ${String(BUDGET - b).padStart(5)} B   ${b <= BUDGET ? "fits" : "OVER"}`);
