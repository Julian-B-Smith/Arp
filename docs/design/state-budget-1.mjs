// Scratch measurement (not a gate): Arp's OWN part of one corner, as horde's seq 18 (ADR-401) counts it, for 1.0 (blend off, D-060).
// Usage: node docs/design/state-budget-1.mjs <repo>
// Counted: values, absolute, names and the blob, as Arp writes them. Left out (horde's, seq 18 ruling 1): origin_id, module_version, basis, the JSON wrapper keys.
// Every figure is BYTES of UTF-8 (Buffer.byteLength), not string length: a name may be non-ASCII, and the budget is bytes.
import { readFileSync } from "node:fs";
const P = JSON.parse(readFileSync(process.argv[2] + "/spec/params.json", "utf8")).params;
const BUDGET = 4096;
const isEnum = p => p.type === "enum" || Array.isArray(p.values) || typeof p.values === "string";
// The longest shortest-round-trip JSON double: 17 significant digits in fixed notation just above 1e-7 (JS switches to exponent form below it).
// A real setting rarely needs it; it is the ceiling "full float width" can reach, so the figure is an upper bound, not a typical save.
const widestFloat = p => { const lo = p.min ?? 0; return lo < 0 ? -0.0000012345678901234567 : 0.0000012345678901234567; };
const longestName = p => { if (p.key === "rate") return "3/32"; if (p.key === "pattern") return "three_three_two";
  return (Array.isArray(p.values) ? p.values.map(String) : [String(p.default)]).reduce((x, y) => y.length > x.length ? y : x, String(p.default)); };
const own = { values: {}, absolute: {}, names: {} };
for (const p of P) { const k = "arp." + p.key, hi = p.max ?? p.default, lo = p.min ?? 0;
  if (p.kind === "continuous") own.values[k] = widestFloat(p);
  else if (isEnum(p)) own.names[k] = longestName(p);
  else own.absolute[k] = p.key === "seed" ? 4294967295 : typeof p.default === "boolean" ? 1 : (String(lo).length > String(hi).length ? lo : hi); }
// The widest /1 step (SPEC 4.3, 4.6): every field written out, each at its longest legal text. `false` outspells `true`; `"chord"` ties `"order"`.
const wideStep = { on: false, tie: false, vel: 200, gate: 200, step: -8, prob: 100, ratchet: 4, trig: 8, pick: "chord" };
const blob1 = name => JSON.stringify({ format: "arp-user-pattern/1", name, length: 16, step_size: -48, step_unit: "semitones", steps: Array(16).fill(wideStep) });
const bytes = s => Buffer.byteLength(s, "utf8");
const part = name => bytes(JSON.stringify({ ...own, blobs: { "arp.userPattern": blob1(name) } }));
const nV = Object.keys(own.values).length, nA = Object.keys(own.absolute).length, nE = Object.keys(own.names).length;
console.log(`keys: ${nV} continuous (values), ${nA} absolute, ${nE} names; budget ${BUDGET} B per corner (ADR-401)`);
const cases = [
  ["no user-pattern blob", bytes(JSON.stringify({ ...own, blobs: {} }))],
  ["/1 blob, 13-byte name (seq 17's)", part("Saved pattern")],
  ["/1 blob, 64-byte ASCII name (horde's name cap)", part("N".repeat(64))],
  // A quote is escaped twice (once in the blob, once as the record's string): 4 bytes each. horde's editor would not write 64 of them; this is the bound.
  ["/1 blob, 64 quote marks (worst escaping)", part('"'.repeat(64))],
];
for (const [name, b] of cases) console.log(`${name.padEnd(48)} ${String(b).padStart(5)} B   left ${String(BUDGET - b).padStart(5)} B   ${b <= BUDGET ? "fits" : "OVER"}`);
