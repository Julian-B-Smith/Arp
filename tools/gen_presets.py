#!/usr/bin/env python3
"""Generate and check Arp's factory presets (ROADMAP T-007 item 3, B550; D-051, D-063).

The presets are horde `horde.module-preset/1` files (integrations/hypersaw/notice-preset-format.md as amended by
response-preset-format-and-randomize.md, seq 14), generated from ONE source, presets/source.json: per preset an id, a
name and only the keys that differ from spec/params.json's defaults. Every other key is filled from the defaults, so
no file is typed by hand.

  python3 tools/gen_presets.py --write   rewrite presets/factory/*.json from the source
  python3 tools/gen_presets.py --check   exit 0 if every rule below holds for presets/factory; else name each failure, exit 1
  python3 tools/gen_presets.py --plant   the must-fail controls: one planted defect per rule, in a scratch copy. Exit 3
                                         and the line "every plant was detected" = every rule went red on its plant.
                                         (Exit 3 is deliberate: a Python crash exits 1, so it cannot pass for success.
                                         Exit 2 = a rule missed its plant, or a setup error.)
  python3 tools/gen_presets.py --flat    the files as flat lines for the C++ loader (tests/core/preset_load.h), source order

Canonical form (the one and only serialisation): UTF-8 JSON, 2-space indent, one leaf per line, the key order below
(top level: format, module, module_version, origin_id, name, preset, names; inside `preset`: scope, values, basis,
absolute; inside values/basis/names/absolute: spec/params.json order), integers as integers, one trailing newline.
Save, load and save again is byte-identical because the loader keeps no state the file lacks.

Where a key goes (seq 10 + seq 14): the 7 continuous keys in `values` with `basis` 0; the 11 enum keys in `names` by
name (rate by its MAIN division name, pattern by bank id or `user`), never in `absolute`; every other key in `absolute`
(ints as themselves, bools as 0 or 1). Every key is `arp.<key>` (seq 10: a cascade Preset at scope `arp`, so `order` is `arp.order`), in `names` too; a bare key is refused.
`names` sits beside `preset` at the top level (seq 14: "a names map beside the Preset"). Every key is present.

Rules (each has a plant): wellformed, module_version, keys, legal, origin, canonical, source, core.
`core` runs the SHIPPED core (build/core/arp_preset_check, tests/core/preset_check.cpp): each preset is loaded through
the core's own parameter API (rnd::setParam / getParam, the core's name tables) and every value must read back equal.
Standard library only. Run by ./verify fast (preset_gate): the plants first, then the check.
"""
from __future__ import annotations

import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PARAMS = ROOT / "spec" / "params.json"
BANK = ROOT / "spec" / "bank" / "starter.json"
SOURCE = ROOT / "presets" / "source.json"
OUT = ROOT / "presets" / "factory"
BUILD_SCRIPT = ROOT / "tools" / "core_test.sh"
CHECKER = ROOT / "build" / "core" / "arp_preset_check"

FORMAT = "horde.module-preset/1"
TOP_KEYS = ["format", "module", "module_version", "origin_id", "name", "preset", "names"]
PRESET_KEYS = ["scope", "values", "basis", "absolute"]
PFX = "arp."   # seq 10: a key `order` at scope `arp` is `arp.order`; every key of values, basis, absolute AND names carries it
ORIGIN = re.compile(r"^arp\.factory\.([a-z][a-z0-9_]*)$")
UINT32_MAX = 2**32 - 1


class Spec:
    """What the rules need from spec/params.json and the bank."""

    def __init__(self):
        raw = PARAMS.read_bytes()
        self.version = hashlib.sha256(raw).hexdigest()
        p = json.loads(raw)
        self.params = p["params"]
        self.keys = [x["key"] for x in self.params]
        self.by_key = {x["key"]: x for x in self.params}
        self.rate_main = [r["name"] for r in p["rate"]]
        self.rate_alias = {r["alias"] for r in p["rate"] if r["alias"]}
        bank_ids = [q["id"] for q in json.loads(BANK.read_bytes())["patterns"]]
        self.enum_names = {}
        for x in self.params:
            if x["type"] != "enum":
                continue
            if x["key"] == "rate":
                self.enum_names["rate"] = self.rate_main
            elif x["key"] == "pattern":
                self.enum_names["pattern"] = bank_ids + ["user"]
            else:
                self.enum_names[x["key"]] = x["values"]

    def section(self, key: str) -> str:
        x = self.by_key[key]
        if x["kind"] == "continuous":
            return "values"
        return "names" if x["type"] == "enum" else "absolute"


# ---------------------------------------------------------------- generation

def canonical(doc: dict) -> bytes:
    return (json.dumps(doc, indent=2, ensure_ascii=False) + "\n").encode("utf-8")


def in_canonical_order(doc: dict, spec: Spec) -> dict:
    """The same content with the canonical key order (top level, preset, then spec/params.json order in each section);
    anything unexpected keeps its place after the known keys, so a stray key is the `keys` rule's to name."""
    def ordered(d, first):
        return {k: d[k] for k in first if k in d} | {k: v for k, v in d.items() if k not in first}
    out = ordered(doc, TOP_KEYS + ["blobs"])
    if isinstance(out.get("preset"), dict):
        pre = ordered(out["preset"], PRESET_KEYS)
        for sec in ("values", "basis", "absolute"):
            if isinstance(pre.get(sec), dict):
                pre[sec] = ordered(pre[sec], [PFX + k for k in spec.keys])
        out["preset"] = pre
    if isinstance(out.get("names"), dict):
        out["names"] = ordered(out["names"], [PFX + k for k in spec.keys])
    return out


def load_source() -> list:
    src = json.loads(SOURCE.read_bytes())
    if src.get("format") != "arp-factory-presets-source/1":
        sys.exit("gen_presets: %s is not an arp-factory-presets-source/1 file" % SOURCE)
    return src["presets"]


def build(entry: dict, spec: Spec) -> dict:
    """The preset document for one source entry: defaults, then the entry's changes."""
    for k in entry["set"]:
        if k not in spec.by_key:
            sys.exit("gen_presets: preset %s sets %r, which is not a key of spec/params.json" % (entry["id"], k))
    sections = {"values": {}, "basis": {}, "names": {}, "absolute": {}}
    for x in spec.params:
        k = x["key"]
        v = entry["set"].get(k, x["default"])
        sec = spec.section(k)
        if sec == "values":
            sections["values"][PFX + k] = v
            sections["basis"][PFX + k] = 0
        elif sec == "names":
            sections["names"][PFX + k] = v
        else:
            sections["absolute"][PFX + k] = int(v) if isinstance(v, bool) else v
    return {
        "format": FORMAT,
        "module": "arp",
        "module_version": spec.version,
        "origin_id": "arp.factory." + entry["id"],
        "name": entry["name"],
        "preset": {"scope": "arp", "values": sections["values"], "basis": sections["basis"], "absolute": sections["absolute"]},
        "names": sections["names"],
    }


def generated(spec: Spec) -> dict:
    """{file name: canonical bytes} for the whole source."""
    return {e["id"] + ".json": canonical(build(e, spec)) for e in load_source()}


def cmd_write() -> int:
    spec = Spec()
    OUT.mkdir(parents=True, exist_ok=True)
    want = generated(spec)
    for f in OUT.glob("*.json"):
        if f.name not in want:
            f.unlink()
    for name, data in want.items():
        (OUT / name).write_bytes(data)
    print("wrote %d presets into presets/factory" % len(want))
    return 0


# ---------------------------------------------------------------- parsing that keeps duplicate keys

class Pairs(list):
    """A JSON object as its (key, value) pairs in file order, so a duplicated key survives parsing."""


def parse(raw: bytes):
    return json.loads(raw.decode("utf-8"), object_pairs_hook=Pairs)


def to_dict(node):
    """Pairs -> dict, recursively (a duplicate keeps its LAST value; `dup_keys` reports the duplicates)."""
    if isinstance(node, Pairs):
        return {k: to_dict(v) for k, v in node}
    return node


def dup_keys(node, path="") -> list:
    out = []
    if isinstance(node, Pairs):
        seen = set()
        for k, v in node:
            if k in seen:
                out.append(path + "/" + k)
            seen.add(k)
            out += dup_keys(v, path + "/" + k)
    return out


# ---------------------------------------------------------------- the rules

def is_int(v) -> bool:
    return isinstance(v, int) and not isinstance(v, bool)


def check_file(raw: bytes, spec: Spec) -> list:
    """[(rule, message)] for one file's bytes, every rule but origin / source / core (those need the whole set)."""
    fails = []
    try:
        node = parse(raw)
    except (ValueError, UnicodeDecodeError) as e:
        return [("wellformed", "not JSON (%s)" % e)]
    if not isinstance(node, Pairs):
        return [("wellformed", "the top level is not an object")]
    doc = to_dict(node)
    fail = lambda rule, msg: fails.append((rule, msg))

    # wellformed
    top = list(doc)
    if top != TOP_KEYS and top != TOP_KEYS + ["blobs"]:
        fail("wellformed", "top-level keys are %s, want %s (+ optional blobs)" % (top, TOP_KEYS))
    if doc.get("format") != FORMAT:
        fail("wellformed", "format is %r, want %r" % (doc.get("format"), FORMAT))
    if doc.get("module") != "arp":
        fail("wellformed", "module is %r, want 'arp'" % (doc.get("module"),))
    oid = doc.get("origin_id")
    if not isinstance(oid, str) or not ORIGIN.match(oid):
        fail("wellformed", "origin_id %r is not arp.factory.<id>" % (oid,))
    if not isinstance(doc.get("name"), str) or not doc.get("name"):
        fail("wellformed", "name is not a non-empty string")
    pre, names = doc.get("preset"), doc.get("names")
    if not isinstance(pre, dict) or list(pre) != PRESET_KEYS:
        fail("wellformed", "preset keys are %s, want %s" % (list(pre) if isinstance(pre, dict) else pre, PRESET_KEYS))
        pre = None
    elif pre["scope"] != "arp":
        fail("wellformed", "preset.scope is %r, want 'arp'" % (pre["scope"],))
    if not isinstance(names, dict):
        fail("wellformed", "names is not an object")
        names = None
    if "blobs" in doc:
        if not (names and names.get(PFX + "pattern") == "user"):
            fail("wellformed", "blobs present but pattern is not user (the user pattern is the only blob)")
        if not (isinstance(doc["blobs"], dict) and list(doc["blobs"]) == [PFX + "userPattern"] and isinstance(doc["blobs"][PFX + "userPattern"], str)):
            fail("wellformed", "blobs must be exactly {%r: <the user pattern text>}" % (PFX + "userPattern"))

    # module_version
    if doc.get("module_version") != spec.version:
        fail("module_version", "%r is not the sha256 of spec/params.json (%s)" % (doc.get("module_version"), spec.version))

    # keys: every key present once, in its own section, and nothing else
    for d in dup_keys(node):
        fail("keys", "key %s appears more than once" % d)
    if pre is not None and names is not None:
        secs = {"values": pre["values"], "basis": pre["basis"], "absolute": pre["absolute"], "names": names}
        if not all(isinstance(s, dict) for s in secs.values()):
            fail("keys", "values, basis, absolute and names must all be objects")
        else:
            for sec_name in list(secs):
                if isinstance(secs[sec_name], dict):
                    for k in secs[sec_name]:
                        if not k.startswith(PFX):
                            fail("keys", "%s key %r has no %r prefix (a bare key is refused)" % (sec_name, k, PFX))
                    secs[sec_name] = {k[len(PFX):]: v for k, v in secs[sec_name].items() if k.startswith(PFX)}
            cont = [k for k in spec.keys if spec.section(k) == "values"]
            for k in spec.keys:
                want = spec.section(k)
                for sec_name in ("values", "names", "absolute"):
                    if (k in secs[sec_name]) != (sec_name == want):
                        fail("keys", "%s %s %s (it belongs in %s)" % (k, "is in" if k in secs[sec_name] else "is missing from", sec_name, want))
            for sec_name, s in secs.items():
                for k in s:
                    if k not in spec.by_key:
                        fail("keys", "%s holds %r, which is not a key of spec/params.json" % (sec_name, k))
            if list(secs["basis"]) != cont:
                fail("keys", "basis keys are %s, want exactly the %d continuous keys %s" % (list(secs["basis"]), len(cont), cont))
            for k, b in secs["basis"].items():
                if not is_int(b) or b != 0:
                    fail("keys", "basis of %s is %r, want 0 (a factory preset is saved under no modulation)" % (k, b))

            # legal: every value inside its key's range / name list
            for k in spec.keys:
                x = spec.by_key[k]
                sec = spec.section(k)
                if k not in secs[sec]:
                    continue  # absent: the keys rule already said so
                v = secs[sec][k]
                if x["type"] == "enum":
                    if not isinstance(v, str):
                        fail("legal", "%s is %r, want a name" % (k, v))
                    elif v not in spec.enum_names[k]:
                        why = "an alias, not the main name" if k == "rate" and v in spec.rate_alias else "not a name"
                        fail("legal", "%s = %r is %s of %s" % (k, v, why, k))
                elif x["type"] == "bool":
                    if not is_int(v) or v not in (0, 1):
                        fail("legal", "%s is %r, want 0 or 1" % (k, v))
                else:
                    lo, hi = (0, UINT32_MAX) if x["type"] == "uint32" else (x["min"], x["max"])
                    if not is_int(v):
                        fail("legal", "%s is %r, want an integer" % (k, v))
                    elif not lo <= v <= hi:
                        fail("legal", "%s = %d is outside %d..%d" % (k, v, lo, hi))

    # canonical: save, load, save is byte-identical
    if raw != canonical(in_canonical_order(doc, spec)):
        fail("canonical", "the bytes are not the canonical re-serialisation of what they parse to")
    return fails


def flat_lines(files: list) -> str:
    """The loader's input: per file `preset <stem>` then `<tag> <key> <rest of line>`, tag v / a (integer) or n (name).
    Tolerant of a broken file (it is the C++ side that must refuse it): a non-integer where an integer belongs is
    written as `?`, a duplicated key is written twice, a section that is missing writes nothing."""
    out = []
    for stem, raw in files:
        out.append("preset " + stem)
        try:
            node = parse(raw)
        except (ValueError, UnicodeDecodeError):
            out.append("unparsable")
            continue
        if not isinstance(node, Pairs):
            out.append("unparsable")
            continue
        top = dict(node)
        pre = top.get("preset")
        sections = []
        if isinstance(pre, Pairs):
            p = dict(pre)
            sections += [("v", p.get("values")), ("a", p.get("absolute"))]
        sections.append(("n", top.get("names")))
        for tag, sec in sections:
            if not isinstance(sec, Pairs):
                continue
            for k, v in sec:
                if tag == "n":
                    out.append("n %s %s" % (k, v if isinstance(v, str) and "\n" not in v else "?"))
                else:
                    out.append("%s %s %s" % (tag, k, str(v) if is_int(v) else "?"))
    return "\n".join(out) + "\n"


_REBUILT = False


def ensure_checker_fresh() -> None:
    """Rebuild the checker once per run, so a standalone --check never runs a stale binary against new core sources
    (a no-op build when current). A tree that was never configured is configured by core_test.sh build."""
    global _REBUILT
    if _REBUILT:
        return
    tree = ROOT / "build" / "core"
    if (tree / "CMakeCache.txt").exists():
        built = subprocess.run(["cmake", "--build", str(tree), "--target", "arp_preset_check", "-j4"], capture_output=True, text=True)
    else:
        built = subprocess.run(["bash", str(BUILD_SCRIPT), "build"], capture_output=True, text=True)
    if built.returncode != 0 or not CHECKER.exists():
        sys.stderr.write(built.stdout + built.stderr)
        sys.exit("gen_presets: cannot build %s" % CHECKER)
    _REBUILT = True


def run_core(files: list) -> list:
    """The `core` rule: the shipped core loads every file through its own parameter API, nothing clamped or refused."""
    ensure_checker_fresh()
    with tempfile.TemporaryDirectory() as td:
        flat = Path(td) / "presets.flat"
        flat.write_text(flat_lines(files), encoding="utf-8")
        r = subprocess.run([str(CHECKER), str(flat)], capture_output=True, text=True)
    fails = []
    got = 0
    for line in r.stdout.splitlines():
        if line.startswith("FAIL"):
            fails.append(("core", line[len("FAIL  "):]))
        elif line.startswith("PASS"):
            got += 1
    if r.returncode != 0 and not fails:
        fails.append(("core", "arp_preset_check exited %d with no FAIL line: %s" % (r.returncode, (r.stdout + r.stderr).strip()[:200])))
    if got + len(fails) != len(files) and not fails:
        fails.append(("core", "the checker reported %d of %d presets" % (got, len(files))))
    return fails


def check_dir(directory: Path, spec: Spec) -> list:
    """Every rule over the preset files of `directory`: [(rule, "<file>: message")] (empty = green)."""
    fails = []
    files = sorted((f.stem, f.read_bytes()) for f in directory.glob("*.json"))
    seen = {}
    for stem, raw in files:
        for rule, msg in check_file(raw, spec):
            fails.append((rule, "%s: %s" % (stem, msg)))
        try:
            doc = to_dict(parse(raw))
            oid = doc.get("origin_id") if isinstance(doc, dict) else None
        except (ValueError, UnicodeDecodeError):
            oid = None
        if isinstance(oid, str):
            seen.setdefault(oid, []).append(stem)
            m = ORIGIN.match(oid)
            if m and m.group(1) != stem:
                fails.append(("origin", "%s: origin_id %s does not match the file name" % (stem, oid)))
    for oid, stems in seen.items():
        if len(stems) > 1:
            fails.append(("origin", "origin_id %s is used by %s" % (oid, ", ".join(stems))))
    # source: the files are exactly what the tool generates from presets/source.json
    want = generated(spec)
    have = {stem + ".json": raw for stem, raw in files}
    for name in sorted(set(want) | set(have)):
        if name not in have:
            fails.append(("source", "%s is in presets/source.json but has no file" % name))
        elif name not in want:
            fails.append(("source", "%s is not in presets/source.json" % name))
        elif have[name] != want[name]:
            fails.append(("source", "%s differs from what presets/source.json generates (regenerate: python3 tools/gen_presets.py --write)" % name))
    fails += [(rule, msg) for rule, msg in run_core(order_for_core(files))]
    return fails


def order_for_core(files: list) -> list:
    """Source order first (Init, then the starters as numbered in the design), anything else after, by name."""
    ids = [e["id"] for e in load_source()]
    rank = {i: n for n, i in enumerate(ids)}
    return sorted(files, key=lambda f: (rank.get(f[0], len(ids)), f[0]))


def cmd_check() -> int:
    spec = Spec()
    if not OUT.is_dir():
        print("FAIL  presets: presets/factory does not exist (python3 tools/gen_presets.py --write)")
        return 1
    fails = check_dir(OUT, spec)
    for rule, msg in fails:
        print("FAIL  presets [%s] %s" % (rule, msg))
    n = len(list(OUT.glob("*.json")))
    if not fails:
        print("PASS  presets: %d files, every rule held (wellformed, module_version, keys, legal, origin, canonical, source, core)" % n)
    return 1 if fails else 0


def cmd_flat() -> int:
    OUT_FILES = [(f.stem, f.read_bytes()) for f in OUT.glob("*.json")]
    sys.stdout.write(flat_lines(order_for_core(OUT_FILES)))
    return 0


# ---------------------------------------------------------------- the plants

def cmd_plant() -> int:
    """One planted defect per rule (several per rule where the rule has several clauses), each applied to a scratch copy
    of the shipped files. A rule that stays green on its plant cannot be trusted. Each plant must make its OWN rule fire."""
    spec = Spec()
    base = {f.name: f.read_bytes() for f in OUT.glob("*.json")}
    if "pairs.json" not in base or "init.json" not in base:
        print("setup error: presets/factory is not generated (python3 tools/gen_presets.py --write)")
        return 2

    def edit(name, fn):
        """A file whose canonical form is rewritten after `fn` mutates the parsed document (so only the intended rule differs)."""
        def go(files):
            doc = json.loads(files[name])
            fn(doc)
            files[name] = canonical(doc)
        return go

    def text(name, old, new):
        def go(files):
            s = files[name].decode("utf-8")
            assert old in s, "plant text %r not found in %s: update the plant" % (old, name)
            files[name] = s.replace(old, new, 1).encode("utf-8")
        return go

    def delete_key(sec, key):
        return lambda d: (d["names"] if sec == "names" else d["preset"][sec]).pop("arp." + key)

    plants = {
        "wellformed: not JSON": ("wellformed", lambda f: f.update({"climb.json": f["climb.json"][:40]})),
        "wellformed: extra top-level key": ("wellformed", edit("climb.json", lambda d: d.update({"extra": 1}))),
        "wellformed: wrong format string": ("wellformed", edit("climb.json", lambda d: d.update({"format": "horde.module-preset/2"}))),
        "wellformed: blobs without a user pattern": ("wellformed", edit("climb.json", lambda d: d.update({"blobs": {"arp.userPattern": "x"}}))),
        "module_version: wrong hash": ("module_version", edit("climb.json", lambda d: d.update({"module_version": "0" * 64}))),
        "keys: a value key missing": ("keys", edit("climb.json", delete_key("values", "gate"))),
        "keys: a basis entry missing": ("keys", edit("climb.json", delete_key("basis", "gate"))),
        "keys: an absolute key missing": ("keys", edit("climb.json", delete_key("absolute", "steps"))),
        "keys: an enum name missing": ("keys", edit("climb.json", delete_key("names", "order"))),
        "keys: a key present twice (text)": ("keys", text("climb.json", '"arp.gate": 80,', '"arp.gate": 80,\n      "arp.gate": 80,')),
        "keys: a key in two sections": ("keys", edit("climb.json", lambda d: d["preset"]["absolute"].update({"arp.gate": 80}))),
        "keys: an enum in absolute": ("keys", edit("climb.json", lambda d: (d["names"].pop("arp.order"), d["preset"]["absolute"].update({"arp.order": 0}))), "is in absolute"),
        "keys: a continuous key in absolute": ("keys", edit("climb.json", lambda d: (d["preset"]["values"].pop("arp.gate"), d["preset"]["basis"].pop("arp.gate"), d["preset"]["absolute"].update({"arp.gate": 80}))), "is in absolute"),
        "keys: an unknown key": ("keys", edit("climb.json", lambda d: d["preset"]["absolute"].update({"arp.mystery": 1}))),
        "keys: a bare key in values (no arp. prefix)": ("keys", edit("climb.json", lambda d: d["preset"]["values"].update({"gate": d["preset"]["values"].pop("arp.gate")})), "prefix"),
        "keys: a bare key in names": ("keys", edit("climb.json", lambda d: d["names"].update({"order": d["names"].pop("arp.order")})), "prefix"),
        "keys: a bare key in absolute": ("keys", edit("climb.json", lambda d: d["preset"]["absolute"].update({"steps": d["preset"]["absolute"].pop("arp.steps")})), "prefix"),
        "keys: basis not 0": ("keys", edit("climb.json", lambda d: d["preset"]["basis"].update({"arp.gate": 1}))),
        "legal: value above its range": ("legal", edit("climb.json", lambda d: d["preset"]["values"].update({"arp.gate": 201}))),
        "legal: value below its range": ("legal", edit("climb.json", lambda d: d["preset"]["absolute"].update({"arp.step_size": -49}))),
        "legal: a float where an integer belongs": ("legal", text("climb.json", '"arp.gate": 80,', '"arp.gate": 80.0,')),
        "legal: a JSON true for a bool": ("legal", text("climb.json", '"arp.enabled": 1,', '"arp.enabled": true,')),
        "wellformed: names placed inside preset": ("wellformed", edit("climb.json", lambda d: (d["preset"].update({"names": d.pop("names")})))),
        "wellformed: a blob with the wrong key": ("wellformed", edit("climb.json", lambda d: (d["names"].update({"arp.pattern": "user"}), d.update({"blobs": {"userPattern": "x"}}))), "blobs must be"),
        "legal: a bool of 2": ("legal", edit("climb.json", lambda d: d["preset"]["absolute"].update({"arp.enabled": 2}))),
        "legal: an unknown enum name": ("legal", edit("climb.json", lambda d: d["names"].update({"arp.order": "sideways"}))),
        "legal: a rate alias, not its main name": ("legal", edit("climb.json", lambda d: d["names"].update({"arp.rate": "1/16D"}))),
        "legal: seed above uint32": ("legal", edit("climb.json", lambda d: d["preset"]["absolute"].update({"arp.seed": 2**32}))),
        "origin: two files with one origin_id": ("origin", edit("climb.json", lambda d: d.update({"origin_id": "arp.factory.init"})), "is used by"),
        "origin: origin_id not matching the file name": ("origin", edit("climb.json", lambda d: d.update({"origin_id": "arp.factory.other"}))),
        "canonical: 4-space indent": ("canonical", lambda f: f.update({"climb.json": json.dumps(json.loads(f["climb.json"]), indent=4).encode() + b"\n"})),
        "canonical: no trailing newline": ("canonical", lambda f: f.update({"climb.json": f["climb.json"].rstrip(b"\n")})),
        "canonical: keys reordered": ("canonical", edit("climb.json", lambda d: d.update({"names": dict(reversed(list(d["names"].items())))}))),
        "source: a legal value changed by hand": ("source", edit("climb.json", lambda d: d["preset"]["values"].update({"arp.gate": 79}))),
        "source: a file missing": ("source", lambda f: f.pop("stabs.json")),
        "source: a file not in the source": ("source", lambda f: f.update({"extra.json": f["init.json"]})),
        "core: a value the core would clamp": ("core", edit("climb.json", lambda d: d["preset"]["values"].update({"arp.gate": 201}))),
        "core: a name the core refuses (alias)": ("core", edit("climb.json", lambda d: d["names"].update({"arp.rate": "1/16D"}))),
        "core: a bool the core would clamp": ("core", edit("climb.json", lambda d: d["preset"]["absolute"].update({"arp.enabled": 2}))),
        "core: a key missing": ("core", edit("climb.json", delete_key("absolute", "steps"))),
        "core: a bare key (no arp. prefix)": ("core", edit("climb.json", lambda d: d["preset"]["absolute"].update({"steps": d["preset"]["absolute"].pop("arp.steps")})), "unknown key"),
        "core: a JSON true for a bool": ("core", text("climb.json", '"arp.enabled": 1,', '"arp.enabled": true,'), "not an integer"),
        "core: a key twice": ("core", text("climb.json", '"arp.gate": 80,', '"arp.gate": 80,\n      "arp.gate": 80,')),
        "core: an enum given as a number": ("core", edit("climb.json", lambda d: (d["names"].pop("arp.order"), d["preset"]["absolute"].update({"arp.order": 0})))),
    }
    # The copy used by every plant is the whole shipped set, so `source`, `origin` and `core` see a realistic directory.
    missed = []
    for label, (rule, mutate, *must) in plants.items():
        files = dict(base)
        mutate(files)
        with tempfile.TemporaryDirectory() as td:
            for name, data in files.items():
                (Path(td) / name).write_bytes(data)
            fails = check_dir(Path(td), spec)
        hit = [m for r, m in fails if r == rule and (not must or must[0] in m)]   # `must`: the clause the plant targets, not just its rule
        if hit:
            print("RED   plant '%s': rule [%s] fired (%s)" % (label, rule, hit[0][:110]))
        else:
            print("GREEN plant '%s': rule [%s] did NOT fire (fired: %s)" % (label, rule, sorted({r for r, _ in fails})))
            missed.append(label)
    # A must-PASS control: the wellformed rule must ACCEPT a correct blob (pattern user + blobs {arp.userPattern: text}), or a rule
    # that rejects every blob would pass all the plants above. (The file then differs from the source, so `source` fires; only `wellformed` is asked.)
    ok_doc = json.loads(base["climb.json"])
    ok_doc["names"]["arp.pattern"] = "user"
    ok_doc["blobs"] = {"arp.userPattern": "{}"}
    bad = [m for r, m in check_file(canonical(ok_doc), spec) if r == "wellformed"]
    if bad:
        print("GREEN control: a correct user-pattern blob was REFUSED by wellformed: %s" % bad[0])
        return 2
    print("PASS  control: pattern=user with a correct blob is accepted by the wellformed rule")
    # The control: the untouched copy must be green, or a plant proves nothing.
    with tempfile.TemporaryDirectory() as td:
        for name, data in base.items():
            (Path(td) / name).write_bytes(data)
        clean = check_dir(Path(td), spec)
    if clean:
        print("setup error: the unplanted control is red: %s" % clean[:3])
        return 2
    if missed:
        return 2
    print("every plant was detected")
    return 3


def main() -> int:
    modes = {"--write": cmd_write, "--check": cmd_check, "--plant": cmd_plant, "--flat": cmd_flat}
    if len(sys.argv) != 2 or sys.argv[1] not in modes:
        print(__doc__)
        return 64
    return modes[sys.argv[1]]()


if __name__ == "__main__":
    sys.exit(main())
