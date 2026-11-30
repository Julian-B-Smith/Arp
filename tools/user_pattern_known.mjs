// user_pattern_known.mjs - the known answers of the user pattern's text (ROADMAP D-065): what the LAB's own reader and writer
// say about a corpus of texts, pinned in tests/core/user_pattern_known.txt, which the C++ suite (tests/core/test_user_pattern_text.cpp)
// then reproduces with core/src/user_pattern_text.cpp. Two checks make the chain: this tool proves the file is what the lab says TODAY
// (so the lab cannot drift from the pin), and the C++ suite proves the core says the same (so the core cannot drift from the lab).
//
//   node tools/user_pattern_known.mjs            check the committed file against the lab; prove each detector on a plant first
//   node tools/user_pattern_known.mjs --write    regenerate the file (a deliberate change of the lab's format needs a decision)
//
// The lab's reader and writer live in its UI section, which a headless run cannot execute whole. So the functions are SLICED out of
// the lab's source by anchor and built with the pieces they use (the core's ArpCore and bank, the lab's own `userObj`): the code
// that runs here is the lab's text, never a copy. A missing anchor throws; a silent mis-slice would make every answer vacuous.
//
// Only inputs on which the lab and the core are MEANT to agree are in the file. The deliberate differences (SPEC 4.6 wins over the lab's
// JavaScript coercions; the core bounds its input) are asserted in the C++ suite instead, each named there.
import { readFileSync, writeFileSync, readdirSync } from "node:fs";

const repoPath = rel => new URL("../" + rel, import.meta.url);
const html = readFileSync(repoPath("lab/arp-lab.html"), "utf8");
const KNOWN = "tests/core/user_pattern_known.txt";
const SAVED = "2026-11-29";   // the date the stubbed clock gives the lab's export, passed as `saved` to the core's writer

function slice(from, to) {
  const a = html.indexOf(from), b = html.indexOf(to, a + 1);
  if (a < 0 || b < 0) throw new Error(`user_pattern_known: anchor not found: ${a < 0 ? from : to}`);
  return html.slice(a, b);
}

// ---- the lab's CORE (as tools/lab_smoke.mjs slices it) and the lab's own reader/writer functions ----
const A = html.indexOf("/* ================= CORE"), B = html.indexOf("/* ================= UI");
if (A < 0 || B < 0 || B <= A) throw new Error("user_pattern_known: CORE/UI banners not found");
const { ArpCore, ARP_BANK } = new Function(html.slice(A, B) + "\n;return { ArpCore, ARP_BANK };")();
if (!html.includes('FORMAT = "arp-user-pattern/1"')) throw new Error("user_pattern_known: the lab's FORMAT constant changed");
const userObjSrc = slice("  const userObj = () =>", "\n").trim();                       // one line, the lab's own
// The lines of the lab that labRead restates (loadPattern touches the DOM, Export is inside an event handler): each is pinned by its exact text,
// so a change to the lab throws here instead of leaving the restatement quietly out of date.
for (const pinned of [
  "    u.length = n.length; u.step_size = n.step_size; u.step_unit = n.step_unit;",
  "    n.steps.forEach((st, i) => { u.steps[i] = Object.assign({}, ARP_BANK.step_defaults, st); });",
  "$(\"libExport\").addEventListener(\"click\", () => {\n      const name = cutName($(\"libName\").value || \"\") || \"My pattern\", f = toFile(name);",
  "new Blob([JSON.stringify(f, null, 2)], { type: \"application/json\" })",
]) if (!html.includes(pinned)) throw new Error("user_pattern_known: the lab's source line this tool restates changed: " + pinned.trim());
const readerSrc = slice("  function checkFormat(obj) {", "  function loadPattern(");           // checkFormat, normalizePattern, toFile
const lab = (() => {
  const FakeDate = function () { };
  FakeDate.prototype.toISOString = () => SAVED + "T00:00:00.000Z";   // toFile stamps `saved` from the clock; pinned here
  const state = { user: null };
  const fns = new Function("ArpCore", "ARP_BANK", "FORMAT", "state", "Date", userObjSrc + "\n" + readerSrc + "\nreturn { userObj, checkFormat, normalizePattern, toFile, cutName };")(ArpCore, ARP_BANK, "arp-user-pattern/1", state, FakeDate);
  return { ...fns, state };
})();

// What the lab does with a text: JSON.parse, checkFormat, then loadPattern's fill (its own lines, restated: it touches the DOM, so it
// cannot be sliced) and toFile + JSON.stringify(f, null, 2), the Export button's bytes. Any throw is a refusal.
const D = ARP_BANK.step_defaults;
function labRead(text, plant) {
  try {
    const obj = lab.checkFormat(JSON.parse(text));
    const n = lab.normalizePattern(obj);
    const steps = Array.from({ length: 16 }, () => Object.assign({}, D));
    n.steps.forEach((st, i) => { steps[i] = Object.assign({}, D, st); });
    lab.state.user = { length: n.length, step_size: n.step_size, step_unit: n.step_unit, steps };
    const exported = JSON.stringify(lab.toFile(lab.cutName(n.name) || "My pattern"), null, 2);   // the Export button's own name line (pinned above): the name is cut AGAIN there
    return { ok: true, name: n.name, length: n.length, size: n.step_size, unit: n.step_unit, steps: n.steps.map(st => Object.assign({}, D, st)), exported };
  } catch { return { ok: false }; }
}

// ---- the line format: <id> TAB <text> TAB <result>, with % escapes for every byte the line cannot carry raw ----
const esc = s => Buffer.from(s, "utf8").reduce((o, b) => o + (b < 0x20 || b >= 0x7f || b === 0x25 ? "%" + b.toString(16).padStart(2, "0").toUpperCase() : String.fromCharCode(b)), "");
const stepStr = st => [st.on ? 1 : 0, st.tie ? 1 : 0, st.vel, st.gate, st.step, st.prob, st.ratchet, st.trig, st.pick].join(",");
function line(id, text) {
  const r = labRead(text);
  const res = r.ok ? ["ok", esc(r.name), r.length, r.size, r.unit, r.steps.map(stepStr).join(";"), esc(r.exported)].join("\t") : "refuse";
  return [id, esc(text), res].join("\t");
}

// ---- the corpus ----
const F = "arp-user-pattern/1";
const j = o => JSON.stringify(o);
const mk = (o, steps) => j({ format: F, ...o, steps: steps ?? [] });
const cases = [];
const add = (id, text) => cases.push([id, text]);

// every file saved in the repo (and the index must list exactly those)
const idx = JSON.parse(readFileSync(repoPath("lab/patterns/index.json"), "utf8"));
const onDisk = readdirSync(repoPath("lab/patterns")).filter(f => f.endsWith(".json") && f !== "index.json").sort();
if (JSON.stringify(onDisk) !== JSON.stringify([...idx.patterns].sort())) throw new Error("user_pattern_known: lab/patterns/index.json does not list exactly the files in lab/patterns/");
for (const f of onDisk) add("file:" + f, readFileSync(repoPath("lab/patterns/" + f), "utf8"));
const base = readFileSync(repoPath("lab/patterns/" + onDisk[0]), "utf8");

// the format rules
add("format-absent", j({ steps: [] }));
for (const [k, v] of [["v2", "arp-user-pattern/2"], ["case", "ARP-USER-PATTERN/1"], ["empty", ""], ["index", "arp-user-pattern-index/1"]]) add("format-" + k, j({ format: v, steps: [] }));
add("format-number", j({ format: 1, steps: [] }));
add("format-null", j({ format: null, steps: [] }));
add("steps-absent", j({ format: F, length: 4 }));
add("steps-object", j({ format: F, steps: {} }));
add("steps-string", j({ format: F, steps: "abc" }));
add("steps-null", j({ format: F, steps: null }));
add("unknown-fields", j({ format: F, saved: "x", origin: { a: [1, 2, { b: null }] }, note: ["z"], steps: [{ pick: 2, colour: "red", more: { deep: [true] } }] }));
add("top-array", "[]");
add("top-null", "null");
add("top-number", "7");
add("top-string", '"arp-user-pattern/1"');
add("empty-text", "");
add("blank-text", " \n\t ");
add("nested-20", "{\"format\":\"" + F + "\",\"steps\":[],\"x\":" + "[".repeat(20) + "]".repeat(20) + "}");
add("duplicate-keys", '{"format":"arp-user-pattern/1","length":3,"length":5,"steps":[{"vel":10,"vel":20}]}');

// length: clamped to 1..16, padded or truncated
for (const l of [0, -5, 1, 2, 15, 16, 17, 100, 8.5, 8.4999, 1e1, 1e308, -1e308, null, 1e999, "n"]) add("length-" + String(l), '{"format":"' + F + '","length":' + (l === 1e999 ? "1e999" : j(l)) + ',"steps":[{"pick":1},{"pick":2},{"pick":3}]}');
add("length-absent-3-steps", mk({}, [{ pick: 1 }, { pick: 2 }, { pick: 3 }]));
add("length-absent-0-steps", mk({}));
add("length-absent-20-steps", mk({}, Array.from({ length: 20 }, (_, i) => ({ vel: i * 10 }))));
add("length-4-of-10", mk({ length: 4 }, Array.from({ length: 10 }, (_, i) => ({ step: i - 5 }))));
add("length-10-of-3", mk({ length: 10 }, [{ on: false }, { tie: true }, { pick: "chord" }]));
add("steps-not-objects", mk({ length: 7 }, [5, null, "x", [1], true, {}, { vel: 7 }]));

// numbers: rounding, clamping, huge, tiny, the grammar's edges
for (const f of [["vel", 0, 200], ["gate", 1, 200], ["step", -8, 8], ["prob", 0, 100], ["ratchet", 1, 4], ["trig", 0, 8]])
  for (const v of [f[1] - 1, f[1], f[2], f[2] + 1, f[1] - 0.5, f[2] + 0.4, 1e30, -1e30, 3.5, -3.5, 0.5, -0.5, 2.5, -2.5]) add(`num-${f[0]}-${v}`, mk({ length: 1 }, [{ [f[0]]: v }]));
for (const raw of ["1e999", "-1e999", "1e-999", "-0", "0.49999999999999994", "0.5000000000000001", "123456789012345678901234567890", "1e400", "1E2", "1e+2", "1e-2", "100.0", "1e99999999999", "-1e99999999999",
  "0.00000000000000000000000000000000000000001", "99.5", "99.49999999999999", "5e-1"]) add("raw-" + raw, '{"format":"' + F + '","length":1,"steps":[{"vel":' + raw + ',"prob":' + raw + '}]}');
add("raw-step-size", '{"format":"' + F + '","step_size":-48.5,"steps":[]}');
for (const s of [-49, -48, 0, 12.5, 48, 49, 1e30, null]) add("step-size-" + s, mk({ step_size: s }));
for (const u of ["degrees", "semitones", "DEGREES", "", null, 1, true]) add("step-unit-" + u, mk({ step_unit: u }));
add("step-size-absent-unit-absent", j({ format: F, steps: [] }));
for (const bad of ["01", "+1", ".5", "1.", "NaN", "Infinity", "0x10", "1e", "--1", "1.e2", "- 1"]) add("bad-number-" + bad, '{"format":"' + F + '","steps":[{"vel":' + bad + '}]}');

// pick: the encoding
for (const p of [1, 2, 3, 4, 5, 6, 7, 8, 0, 9, 10, 11, -1, 3.5, 8.5, 0.5, "3", "8", "1", "order", "low", "high", "chord", "LOW", "", "x", true, false, null, [], {}, [3]])
  add("pick-" + j(p), mk({ length: 1 }, [{ pick: p }]));
add("pick-3.0", '{"format":"' + F + '","length":1,"steps":[{"pick":3.0}]}');
add("pick-3e0", '{"format":"' + F + '","length":1,"steps":[{"pick":3e0}]}');
add("pick-30e-1", '{"format":"' + F + '","length":1,"steps":[{"pick":30e-1}]}');

// wrong types read as the default (D-067: the lab is as strict as SPEC 4.6 and the core)
add("wrong-types-step", mk({ length: 3 }, [{ vel: "50", on: null, tie: 1, gate: true, step: [2], prob: {}, ratchet: "3", trig: "2" }, { on: "false", tie: "true", vel: null }, { on: 0, tie: 1, step: false }]));
add("wrong-types-top", j({ format: F, length: "5", step_size: "7", step_unit: ["degrees"], name: 5, steps: [{}, {}] }));
add("wrong-type-length-array", j({ format: F, length: [3], steps: [{}, {}, {}] }));
// booleans
add("bool-on-off", mk({ length: 3 }, [{ on: false }, { tie: true }, { on: false, tie: true }]));
add("bool-defaults-explicit", mk({ length: 1 }, [{ on: true, tie: false, vel: 100, gate: 100, step: 0, prob: 100, ratchet: 1, trig: 0, pick: "order" }]));

// names: trimmed, cut at 60 UTF-16 units (a cut inside a surrogate pair drops the pair: the lab's cutName and the core agree, D-067), "Untitled", escapes.
const rep = (c, n) => c.repeat(n);
for (const [k, n] of [["absent", undefined], ["empty", ""], ["blank", "  \t "], ["padded", "  x  "], ["60", rep("a", 60)], ["61", rep("a", 61)], ["100", rep("é", 100)], ["number", 5], ["null", null],
  ["nbsp", "   hi 　﻿"], ["controls", "a\tb\nc\r\"d\\e\u0001\u001f"], ["slash", "a/b\\/c"], ["emoji-fits", rep("a", 58) + "\u{1F600}"], ["emoji-over", rep("a", 59) + "\u{1F600}x"], ["emoji-over-end", rep("a", 59) + "\u{1F600}"], ["emoji-30", rep("\u{1F600}", 30)], ["emoji-31", rep("\u{1F600}", 31)], ["emoji-mid", rep("a", 10) + "\u{1F600}" + rep("a", 10)],
["cjk", "パターン   "], ["trailing-after-cut", rep("a", 58) + "  b"], ["trailing-after-cut-59", rep("a", 59) + " b"], ["trailing-after-cut-emoji", rep("a", 58) + " \u{1F600}"], ["nul", "a\u0000b"], ["long-2000", rep("n", 2000)], ["long-emoji", rep("\u{1F600}", 300)]]) {
  const o = { format: F, steps: [{ pick: 1 }] };
  if (n !== undefined) o.name = n;
  add("name-" + k, j(o));
}
add("name-escaped-form", '{"format":"' + F + '","name":"\\u0041\\u00e9\\ud83d\\ude00\\n\\/","steps":[]}');
add("name-key-escaped", '{"format":"' + F + '","n\\u0061me":"via escaped key","steps":[]}');
add("long-unknown-3000", '{"format":"' + F + '","note":"' + rep("z", 3000) + '","steps":[{"vel":5}]}');

// syntax the lab (JSON.parse) refuses, and the core must too
const ok = '{"format":"' + F + '","steps":[]}';
add("trailing-garbage", ok + " x");
add("trailing-second-value", ok + ok);
add("trailing-comma-object", '{"format":"' + F + '","steps":[],}');
add("trailing-comma-array", '{"format":"' + F + '","steps":[1,]}');
add("single-quotes", "{'format':'" + F + "','steps':[]}");
add("unquoted-key", '{format:"' + F + '","steps":[]}');
add("comment", '{"format":"' + F + '",/*c*/"steps":[]}');
add("raw-tab-in-string", '{"format":"' + F + '","name":"a\tb","steps":[]}');
add("raw-newline-in-string", '{"format":"' + F + '","name":"a\nb","steps":[]}');
add("bad-escape", '{"format":"' + F + '","name":"a\\qb","steps":[]}');
add("short-u-escape", '{"format":"' + F + '","name":"a\\u12","steps":[]}');
// (Not here: an escaped lone surrogate, which JSON.parse keeps and the core refuses, since UTF-8 cannot hold it; the C++ suite asserts that one.)
add("formfeed-whitespace", '{"format":"' + F + '",\f"steps":[]}');
add("missing-colon", '{"format" "' + F + '","steps":[]}');
add("missing-comma", '{"format":"' + F + '" "steps":[]}');
add("value-literal-typo", '{"format":"' + F + '","steps":[{"on":tru}]}');
add("crlf-whitespace", '{\r\n"format":"' + F + '",\r\n"steps":[]\r\n}');
for (const cut of [1, 2, 9, 20, 30, 45, 60, 100, 150, 200, 260, 300]) if (cut < base.trimEnd().length) add("truncated-at-" + cut, base.slice(0, cut));
add("truncated-in-string", '{"format":"arp-user-pat');
add("truncated-in-escape", '{"format":"' + F + '","name":"a\\');
add("truncated-in-u-escape", '{"format":"' + F + '","name":"a\\u00');
add("truncated-in-number", '{"format":"' + F + '","steps":[{"vel":1e');
add("truncated-after-comma", '{"format":"' + F + '",');
add("truncated-array", '{"format":"' + F + '","steps":[{"vel":1},');

// seeded random patterns (mulberry32 over a fixed seed; no wall clock, no Math.random): well-typed fields of every flavour and range
let seed = 0x5eed1234;
const rnd = () => { seed = (seed + 0x6D2B79F5) >>> 0; let t = seed; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const pickOf = a => a[Math.floor(rnd() * a.length)];
const num = (lo, hi) => pickOf([lo, hi, lo - 1, hi + 1, Math.round(lo + rnd() * (hi - lo)), lo + rnd() * (hi - lo), 1e20, -1e20, 0]);
for (let n = 0; n < 24; n++) {
  const len = pickOf([1, 4, 8, 9, 16, 17, 3, 12]);
  const steps = Array.from({ length: pickOf([len, len, len + 3, Math.max(0, len - 2)]) }, () => {
    const o = {};
    if (rnd() < 0.2) o.on = rnd() < 0.5;
    if (rnd() < 0.2) o.tie = rnd() < 0.5;
    if (rnd() < 0.4) o.vel = num(0, 200);
    if (rnd() < 0.3) o.gate = num(1, 200);
    if (rnd() < 0.4) o.step = num(-8, 8);
    if (rnd() < 0.3) o.prob = num(0, 100);
    if (rnd() < 0.2) o.ratchet = num(1, 4);
    if (rnd() < 0.2) o.trig = num(0, 8);
    if (rnd() < 0.5) o.pick = pickOf([1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 2.5, "order", "low", "high", "chord", "bogus", null]);
    return o;
  });
  add("random-" + n, j({ format: F, name: "r" + n, length: num(1, 16), step_size: num(-48, 48), step_unit: pickOf(["semitones", "degrees", "x"]), steps }));
}

// The lab reads its own Export, and so must the core's writer's output: every readable file/random/name case is added again as the exact
// bytes of the lab's export of it (which the core's writer reproduces, UT1), so the lab and the core each READ the canonical form identically.
for (const [id, text] of cases.slice()) {
  if (!/^(file:|random-|name-)/.test(id)) continue;
  const r = labRead(text);
  if (r.ok) add("export-of:" + id, r.exported);
}

const header = [
  "# user_pattern_known.txt - what the LAB's reader and writer say about each text (tools/user_pattern_known.mjs generates it; do not edit by hand).",
  "# The C++ suite (tests/core/test_user_pattern_text.cpp) must read each text to the same answer with core/src/user_pattern_text.cpp, and write the same export.",
  "# columns: id TAB text TAB result. result: `refuse`, or `ok` TAB name TAB length TAB step_size TAB step_unit TAB steps TAB export (the lab's Export bytes, saved=" + SAVED + ").",
  "# steps: on,tie,vel,gate,step,prob,ratchet,trig,pick joined by `;`. Bytes outside 0x20..0x7e and `%` are written %XX.",
];
function generate() { return header.concat(cases.map(([id, text]) => line(id, text))).join("\n") + "\n"; }

// ---- run ----
if (process.argv.includes("--write")) {
  writeFileSync(repoPath(KNOWN), generate());
  console.log(`wrote ${KNOWN}: ${cases.length} cases`);
  process.exit(0);
}
let fail = 0;
const check = (okk, msg) => { console.log(`  ${okk ? "PASS" : "FAIL"}  ${msg}`); if (!okk) fail = 1; };
const committed = readFileSync(repoPath(KNOWN), "utf8");
const fresh = generate();
// plants: the comparison must go red on (a) one answer of the lab changed, (b) a case missing from the file, (c) a stale text
const flip = (s, from, to) => { const i = s.indexOf(from); return i < 0 ? s : s.slice(0, i) + to + s.slice(i + from.length); };
check(flip(fresh, "\tok\t", "\trefuse\t") !== fresh && flip(fresh, "\tok\t", "\trefuse\t") !== committed, "plant fires: a lab answer flipped from ok is a different file than the committed one");
check(fresh.split("\n").slice(0, -2).join("\n") + "\n" !== committed, "plant fires: a file missing its last case differs from the committed one");
check(flip(fresh, "file:", "fime:") !== committed, "plant fires: a renamed case differs from the committed one");
check(committed === fresh, `${KNOWN} is what the lab's own reader and writer produce today (${cases.length} cases, ${fresh.split("\n").filter(l => l.includes("\tok\t")).length} readable, ${fresh.split("\n").filter(l => l.endsWith("\trefuse")).length} refused)`);
if (committed !== fresh) console.log("  regenerate with: node tools/user_pattern_known.mjs --write (only for a deliberate change of the lab's format, with a decision)");
// the lab's name cut is idempotent: cutName(cutName(x)) === cutName(x), over the corpus's names and the cases that end a cut on whitespace
{
  const names = ["", "  ", " x ", "a".repeat(100), "a".repeat(59) + " b", "a".repeat(58) + " \u{1F600}", "a".repeat(58) + "  b", "a".repeat(59) + "\u{1F600}x", "\u3000x\u3000", "\u{1F600}".repeat(31), " ".repeat(70) + "x"];
  const bad = names.filter(n => lab.cutName(lab.cutName(n)) !== lab.cutName(n));
  check(bad.length === 0, `the lab's cutName is idempotent over ${names.length} names (incl. a cut that ends on whitespace)`);
  check(lab.cutName("a".repeat(59) + " b") === "a".repeat(59), "plant-free known answer: 59 'a' + ' b' is cut to 59 'a' (the trailing space after the cut is trimmed)");
}
// the slice itself must be the lab's code: a perturbed copy of its source must read differently (a vacuous harness would not notice)
{
  const probe = new Function("ArpCore", "ARP_BANK", "FORMAT", "state", "Date", userObjSrc + "\n" + readerSrc.replace('obj.format !== FORMAT', 'false') + "\nreturn { checkFormat };")(ArpCore, ARP_BANK, F, { user: null }, function () { });
  let accepted = false;
  try { probe.checkFormat({ format: "other", steps: [] }); accepted = true; } catch { }
  let refused = false;
  try { lab.checkFormat({ format: "other", steps: [] }); } catch { refused = true; }
  check(accepted && refused, "plant fires: the sliced reader refuses a foreign format, and the same slice with that rule removed accepts it");
}
process.exit(fail);
