// test_user_pattern_text.cpp - the user pattern's text in the core (D-065): arp::readUserPattern / arp::writeUserPattern.
// Same charter as the other suites: every detector is preceded by its planted fault (the core's own UserTextPlants, compiled in only
// because this target defines ARP_PLANTS), and a plant that does not fire is a blind detector and is itself a FAIL.
//
//   UT1  known answers: tests/core/user_pattern_known.txt holds what the LAB's reader and writer say about each text
//        (tools/user_pattern_known.mjs generates it, and tools/core_test.sh proves it is current); the core must read each text to the
//        same pattern and name, refuse the same texts, and write the lab's Export bytes. Every file in lab/patterns/ is among them.
//   UT2  each rule of SPEC 4.6's format, one check beside the plant that breaks it (the table `kRules`).
//   UT3  hostile text: truncated JSON at every cut, every JSON type in every field, huge numbers, deep nesting, long strings, an
//        oversized text, invalid UTF-8, and a seeded fuzz: a refusal always has a reason, nothing crashes, anything accepted is valid.
//   UT4  the remaining deliberate differences from the lab (the core bounds its input), each named.
//   UT5  write, read, write is byte-identical; a pattern read from text is what Core::setUserPattern keeps.
#include "test_user_pattern_text.h"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "arp/core.h"
#include "arp/user_pattern_text.h"
#include "check.h"

#ifndef ARP_USER_PATTERN_KNOWN
#error "ARP_USER_PATTERN_KNOWN must name tests/core/user_pattern_known.txt (tests/core/CMakeLists.txt defines it)"
#endif
#ifndef ARP_LAB_PATTERNS_DIR
#error "ARP_LAB_PATTERNS_DIR must name lab/patterns (tests/core/CMakeLists.txt defines it)"
#endif

namespace arp_test {
namespace {

using arp::UserPattern;
using arp::UserPatternRead;
using arp::UserTextPlants;

constexpr const char* kSaved = "2026-11-29";   // the date the known file's lab exports carry
const std::string F = "arp-user-pattern/1";
const std::string kHead = "{\"format\":\"arp-user-pattern/1\",";   // an object opened and left open, for the truncation rules

std::string pctDecode(const std::string& s) {
  std::string o;
  for (std::size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '%' && i + 2 < s.size()) {
      o.push_back(static_cast<char>(std::stoi(s.substr(i + 1, 2), nullptr, 16)));
      i += 2;
    } else {
      o.push_back(s[i]);
    }
  }
  return o;
}
std::vector<std::string> splitTabs(const std::string& line) {
  std::vector<std::string> f;
  std::size_t a = 0;
  for (;;) {
    const std::size_t b = line.find('\t', a);
    f.push_back(line.substr(a, b == std::string::npos ? std::string::npos : b - a));
    if (b == std::string::npos) return f;
    a = b + 1;
  }
}
std::string slurp(const std::string& path, bool& ok) {
  std::ifstream in(path, std::ios::binary);
  ok = static_cast<bool>(in);
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

// The reading in the known file's own notation: on,tie,vel,gate,step,prob,ratchet,trig,pick per step, joined by ';'.
std::string pickStr(std::int32_t k) {
  return k == arp::kPickOrder ? "order" : k == arp::kPickLow ? "low" : k == arp::kPickHigh ? "high" : k == arp::kPickChord ? "chord" : std::to_string(k);
}
std::string stepsStr(const UserPattern& p) {
  std::string o;
  for (int i = 0; i < p.length; ++i) {
    const arp::PatternStep& s = p.steps[i];
    if (i) o += ';';
    o += std::to_string(s.on) + "," + std::to_string(s.tie) + "," + std::to_string(s.vel) + "," + std::to_string(s.gate) + "," + std::to_string(s.step) + "," +
         std::to_string(s.prob) + "," + std::to_string(s.ratchet) + "," + std::to_string(s.trig) + "," + pickStr(s.pick);
  }
  return o;
}
bool samePattern(const UserPattern& a, const UserPattern& b) {
  if (a.length != b.length || a.stepSize != b.stepSize || a.stepUnit != b.stepUnit) return false;
  for (int i = 0; i < arp::kMaxUserSteps; ++i) {
    const arp::PatternStep &x = a.steps[i], &y = b.steps[i];
    if (x.on != y.on || x.tie != y.tie || x.vel != y.vel || x.gate != y.gate || x.step != y.step || x.prob != y.prob || x.ratchet != y.ratchet || x.trig != y.trig || x.pick != y.pick) return false;
  }
  return true;
}
// Anything the reader accepts must be exactly what setUserPattern's rules would keep (SPEC 4.6: one validation).
bool isValid(const UserPattern& p) { return samePattern(p, arp::validatedUserPattern(p)); }

struct Known {
  std::string id, text;
  bool ok = false;
  std::string name, length, size, unit, steps, exported;
};
std::vector<Known> loadKnown(bool& found) {
  std::vector<Known> v;
  bool ok = false;
  const std::string all = slurp(ARP_USER_PATTERN_KNOWN, ok);
  found = ok;
  std::istringstream in(all);
  for (std::string line; std::getline(in, line);) {
    if (line.empty() || line[0] == '#') continue;
    const std::vector<std::string> f = splitTabs(line);
    Known k;
    k.id = f[0];
    k.text = pctDecode(f[1]);
    k.ok = f.size() > 2 && f[2] == "ok";
    if (k.ok && f.size() == 9) {
      k.name = pctDecode(f[3]); k.length = f[4]; k.size = f[5]; k.unit = f[6]; k.steps = f[7]; k.exported = pctDecode(f[8]);
    } else if (k.ok) {
      k.ok = false;
      k.id += " (MALFORMED LINE)";
    }
    v.push_back(k);
  }
  return v;
}

// A known answer's verdict on a reader (the real one, or a planted one). Returns "" when the reader agrees, else why not.
std::string disagrees(const Known& k, const UserTextPlants* pl) {
  const UserPatternRead r = pl ? arp::readUserPattern(k.text, *pl) : arp::readUserPattern(k.text);
  if (r.ok != k.ok) return k.ok ? "refused (" + r.reason + ")" : "accepted";
  if (!k.ok) return r.reason.empty() ? "refused without a reason" : "";
  if (r.name != k.name) return "name";
  if (std::to_string(r.pattern.length) != k.length) return "length";
  if (std::to_string(r.pattern.stepSize) != k.size) return "step_size";
  if (std::string(arp::kStepUnitNames[static_cast<int>(r.pattern.stepUnit)]) != k.unit) return "step_unit";
  if (stepsStr(r.pattern) != k.steps) return "steps";
  const std::string out = pl ? arp::writeUserPattern(r.pattern, r.name, kSaved, *pl) : arp::writeUserPattern(r.pattern, r.name, kSaved);
  if (out != k.exported) return "export bytes";
  return "";
}

void testKnownAnswers() {
  bool found = false;
  const std::vector<Known> known = loadKnown(found);
  check(found && known.size() > 200, "UT1 the known-answer file is there and holds " + std::to_string(known.size()) + " cases");
  // The detector comes first: a reader with ONE rule broken must disagree with the file somewhere (blind detector = FAIL).
  struct P { const char* name; void (*set)(UserTextPlants&); };
  static const P planted[] = {
      {"acceptAnyFormat", [](UserTextPlants& p) { p.acceptAnyFormat = true; }}, {"lengthFromSteps", [](UserTextPlants& p) { p.lengthFromSteps = true; }},
      {"noPad", [](UserTextPlants& p) { p.noPad = true; }},                   {"noValidate", [](UserTextPlants& p) { p.noValidate = true; }},
      {"noRound", [](UserTextPlants& p) { p.noRound = true; }},
      {"nonFiniteClamps", [](UserTextPlants& p) { p.nonFiniteClamps = true; }}, {"noNameCap", [](UserTextPlants& p) { p.noNameCap = true; }},
      {"eofClosesContainers", [](UserTextPlants& p) { p.eofClosesContainers = true; }}, {"trailingGarbageOk", [](UserTextPlants& p) { p.trailingGarbageOk = true; }},
      {"writeAllFields", [](UserTextPlants& p) { p.writeAllFields = true; }},
      {"writeNoEscape", [](UserTextPlants& p) { p.writeNoEscape = true; }},
  };
  for (const P& p : planted) {
    UserTextPlants pl;
    p.set(pl);
    int bad = 0;
    std::string first;
    for (const Known& k : known) {
      const std::string d = disagrees(k, &pl);
      if (!d.empty() && ++bad == 1) first = k.id + ": " + d;
    }
    plant(bad > 0, std::string("UT1 the known-answer comparison catches the reader/writer with ") + p.name + " (" + std::to_string(bad) + " cases differ; first " + first + ")");
  }
  int bad = 0;
  std::string first;
  int okN = 0, refusedN = 0;
  for (const Known& k : known) {
    (k.ok ? okN : refusedN)++;
    const std::string d = disagrees(k, nullptr);
    if (!d.empty() && ++bad == 1) first = k.id + ": " + d;
  }
  check(bad == 0, "UT1 the core reads and writes all " + std::to_string(known.size()) + " known cases as the lab does (" + std::to_string(okN) + " read with the lab's Export bytes reproduced, " +
                      std::to_string(refusedN) + " refused with a reason)" + (bad ? "; first difference " + first : ""));

  // every file in lab/patterns/ is among the known cases, byte for byte, and no file is missing from them
  std::vector<std::string> onDisk;
  for (const auto& e : std::filesystem::directory_iterator(ARP_LAB_PATTERNS_DIR)) {
    const std::string n = e.path().filename().string();
    if (e.path().extension() == ".json" && n != "index.json") onDisk.push_back(n);
  }
  int matched = 0;
  for (const std::string& n : onDisk) {
    bool ok = false;
    const std::string text = slurp(std::string(ARP_LAB_PATTERNS_DIR) + "/" + n, ok);
    for (const Known& k : known)
      if (k.id == "file:" + n && k.text == text && k.ok) ++matched;
  }
  check(!onDisk.empty() && matched == static_cast<int>(onDisk.size()), "UT1 every file in lab/patterns/ (" + std::to_string(onDisk.size()) + ") is a known case with identical bytes, and the core reads it as the lab does");
  int fileCases = 0;
  for (const Known& k : known) fileCases += k.id.rfind("file:", 0) == 0;
  check(fileCases == static_cast<int>(onDisk.size()), "UT1 the known file names no pattern file that is not on disk");
}

// ---- UT2: the rules, each beside the plant that breaks it ----
std::string steps(const std::string& body) { return "{\"format\":\"" + F + "\"," + body + "}"; }
UserPatternRead rd(const std::string& t, const UserTextPlants* pl) { return pl ? arp::readUserPattern(t, *pl) : arp::readUserPattern(t); }

struct Rule {
  const char* name;
  void (*set)(UserTextPlants&);
  std::function<bool(const UserTextPlants*)> holds;
};
std::string nested(int n, const char* open, const char* close) {
  std::string s;
  for (int i = 0; i < n; ++i) s += open;
  for (int i = 0; i < n; ++i) s += close;
  return s;
}

void testRules() {
  const std::vector<Rule> rules = {
      {"acceptAnyFormat", [](UserTextPlants& p) { p.acceptAnyFormat = true; },
       [](const UserTextPlants* p) { return !rd("{\"format\":\"arp-user-pattern/2\",\"steps\":[]}", p).ok && !rd("{\"steps\":[]}", p).ok && !rd("{\"format\":1,\"steps\":[]}", p).ok && rd(steps("\"steps\":[]"), p).ok; }},
      {"unknownFieldFatal", [](UserTextPlants& p) { p.unknownFieldFatal = true; },
       [](const UserTextPlants* p) { const auto r = rd(steps("\"saved\":\"x\",\"extra\":{\"a\":[1]},\"steps\":[{\"pick\":2,\"colour\":1}]"), p); return r.ok && r.pattern.steps[0].pick == 2; }},
      {"lengthFromSteps", [](UserTextPlants& p) { p.lengthFromSteps = true; },
       [](const UserTextPlants* p) { const auto r = rd(steps("\"length\":2,\"steps\":[{},{},{},{},{}]"), p); return r.ok && r.pattern.length == 2; }},
      {"noPad", [](UserTextPlants& p) { p.noPad = true; },
       [](const UserTextPlants* p) { const auto r = rd(steps("\"length\":3,\"steps\":[{\"vel\":50}]"), p); return r.ok && r.pattern.length == 3 && r.pattern.steps[0].vel == 50 && r.pattern.steps[2].on && r.pattern.steps[2].vel == 100; }},
      {"noValidate", [](UserTextPlants& p) { p.noValidate = true; },
       [](const UserTextPlants* p) {
         const auto r = rd(steps("\"length\":99,\"step_size\":99,\"steps\":[{\"vel\":500,\"gate\":0,\"step\":-9,\"prob\":101,\"ratchet\":9,\"trig\":-1,\"pick\":9}]"), p);
         return r.ok && r.pattern.length == 16 && r.pattern.stepSize == 48 && r.pattern.steps[0].vel == 200 && r.pattern.steps[0].gate == 1 && r.pattern.steps[0].step == -8 &&
                r.pattern.steps[0].prob == 100 && r.pattern.steps[0].ratchet == 4 && r.pattern.steps[0].trig == 0 && isValid(r.pattern);
       }},
      {"pickStringDigits", [](UserTextPlants& p) { p.pickStringDigits = true; },
       [](const UserTextPlants* p) {
         const auto r = rd(steps("\"length\":6,\"steps\":[{\"pick\":3},{\"pick\":\"3\"},{\"pick\":\"low\"},{\"pick\":\"high\"},{\"pick\":\"chord\"},{\"pick\":9}]"), p);
         return r.ok && r.pattern.steps[0].pick == 3 && r.pattern.steps[1].pick == arp::kPickOrder && r.pattern.steps[2].pick == arp::kPickLow && r.pattern.steps[3].pick == arp::kPickHigh &&
                r.pattern.steps[4].pick == arp::kPickChord && r.pattern.steps[5].pick == arp::kPickOrder;
       }},
      {"wrongTypeFatal", [](UserTextPlants& p) { p.wrongTypeFatal = true; },
       [](const UserTextPlants* p) { const auto r = rd(steps("\"length\":1,\"steps\":[{\"vel\":\"50\",\"on\":7,\"gate\":[1],\"step\":{},\"pick\":true}]"), p); return r.ok && r.pattern.steps[0].vel == 100 && r.pattern.steps[0].on && r.pattern.steps[0].gate == 100; }},
      {"noRound", [](UserTextPlants& p) { p.noRound = true; },
       [](const UserTextPlants* p) {
         const auto r = rd(steps("\"length\":4,\"steps\":[{\"vel\":50.5},{\"vel\":50.49},{\"vel\":-0.5},{\"step\":-2.5}]"), p);
         return r.ok && r.pattern.steps[0].vel == 51 && r.pattern.steps[1].vel == 50 && r.pattern.steps[2].vel == 0 && r.pattern.steps[3].step == -2;
       }},
      {"nonFiniteClamps", [](UserTextPlants& p) { p.nonFiniteClamps = true; },
       [](const UserTextPlants* p) { const auto r = rd(steps("\"length\":2,\"steps\":[{\"vel\":1e999},{\"vel\":-1e400}]"), p); return r.ok && r.pattern.steps[0].vel == 100 && r.pattern.steps[1].vel == 100; }},
      {"noDepthLimit", [](UserTextPlants& p) { p.noDepthLimit = true; },
       [](const UserTextPlants* p) { return rd(steps("\"x\":" + nested(31, "[", "]") + ",\"steps\":[]"), p).ok && !rd(steps("\"x\":" + nested(32, "[", "]") + ",\"steps\":[]"), p).ok; }},
      {"noInputCap", [](UserTextPlants& p) { p.noInputCap = true; },
       [](const UserTextPlants* p) {
         std::string d = steps("\"steps\":[]");
         d.append(arp::kMaxUserPatternTextBytes - d.size(), ' ');   // exactly at the limit: read
         const bool atLimit = rd(d, p).ok;
         d.push_back(' ');                                          // one byte over: refused
         return atLimit && !rd(d, p).ok;
       }},
      {"noUtf8Check", [](UserTextPlants& p) { p.noUtf8Check = true; },
       [](const UserTextPlants* p) { return !rd(steps("\"name\":\"a\xFF" "b\",\"steps\":[]"), p).ok && !rd(steps("\"name\":\"a\xC0\xAF" "b\",\"steps\":[]"), p).ok && rd(steps("\"name\":\"\xC3\xA9\",\"steps\":[]"), p).ok; }},
      {"eofClosesContainers", [](UserTextPlants& p) { p.eofClosesContainers = true; },
       [](const UserTextPlants* p) { return !rd(kHead + "\"steps\":[{\"vel\":1},", p).ok && !rd(kHead + "\"steps\":[{\"vel\":1}", p).ok && !rd(kHead, p).ok && !rd("{", p).ok; }},
      {"trailingGarbageOk", [](UserTextPlants& p) { p.trailingGarbageOk = true; },
       [](const UserTextPlants* p) { return !rd(steps("\"steps\":[]") + " x", p).ok && !rd(steps("\"steps\":[]") + steps("\"steps\":[]"), p).ok && rd(steps("\"steps\":[]") + " \n\t ", p).ok; }},
      {"noNameCap", [](UserTextPlants& p) { p.noNameCap = true; },
       [](const UserTextPlants* p) {
         const auto r = rd(steps("\"name\":\"  " + std::string(100, 'a') + "  \",\"steps\":[]"), p);
         const UserPattern u;
         const std::string w = p ? arp::writeUserPattern(u, std::string(100, 'a'), "", *p) : arp::writeUserPattern(u, std::string(100, 'a'));   // the writer cuts as the reader does
         return r.ok && r.name == std::string(60, 'a') && w.find("\"" + std::string(60, 'a') + "\"") != std::string::npos;
       }},
      {"noBomSkip", [](UserTextPlants& p) { p.noBomSkip = true; },
       [](const UserTextPlants* p) { return rd("\xEF\xBB\xBF" + steps("\"steps\":[]"), p).ok && rd(steps("\"steps\":[]"), p).ok; }},
      {"splitSurrogatePair", [](UserTextPlants& p) { p.splitSurrogatePair = true; },
       [](const UserTextPlants* p) {
         const auto r = rd(steps("\"name\":\"" + std::string(59, 'a') + "\xF0\x9F\x98\x80x\",\"steps\":[]"), p);
         const auto r2 = rd(steps("\"name\":\"" + std::string(58, 'a') + "\xF0\x9F\x98\x80x\",\"steps\":[]"), p);
         return r.ok && r.name == std::string(59, 'a') && r2.ok && r2.name == std::string(58, 'a') + "\xF0\x9F\x98\x80";
       }},
      {"acceptLoneSurrogate", [](UserTextPlants& p) { p.acceptLoneSurrogate = true; },
       [](const UserTextPlants* p) {
         for (const char* esc : {"a\\ud800b", "a\\udc00b", "a\\ud800\\u0041", "a\\ud800", "a\\ud800\\ud800\\udc00"})
           if (rd(steps(std::string("\"name\":\"") + esc + "\",\"steps\":[]"), p).ok) return false;
         return rd(steps("\"name\":\"\\ud83d\\ude00\",\"steps\":[]"), p).ok;   // a proper pair reads
       }},
      {"writeAllFields", [](UserTextPlants& p) { p.writeAllFields = true; },
       [](const UserTextPlants* p) { UserPattern u; u.length = 2; u.steps[1].vel = 30; const std::string t = p ? arp::writeUserPattern(u, "n", "", *p) : arp::writeUserPattern(u, "n"); return t.find("\"vel\": 30") != std::string::npos && t.find("\"gate\"") == std::string::npos && t.find("    {},") != std::string::npos; }},
      {"writeNoEscape", [](UserTextPlants& p) { p.writeNoEscape = true; },
       [](const UserTextPlants* p) { const UserPattern u; const std::string t = p ? arp::writeUserPattern(u, "a\"b\\c\n\x01", "", *p) : arp::writeUserPattern(u, "a\"b\\c\n\x01"); return t.find("\"name\": \"a\\\"b\\\\c\\n\\u0001\"") != std::string::npos; }},
      {"writeNoValidate", [](UserTextPlants& p) { p.writeNoValidate = true; },
       [](const UserTextPlants* p) { UserPattern u; u.length = 99; u.steps[0].vel = 500; const std::string t = p ? arp::writeUserPattern(u, "n", "", *p) : arp::writeUserPattern(u, "n"); return t.find("\"length\": 16") != std::string::npos && t.find("\"vel\": 200") != std::string::npos && t.find("500") == std::string::npos; }},
  };
  for (const Rule& r : rules) {
    UserTextPlants pl;
    r.set(pl);
    plant(!r.holds(&pl), std::string("UT2 the rule check fails on the reader/writer with ") + r.name);
    check(r.holds(nullptr), std::string("UT2 rule holds on the shipped reader/writer (guarded by ") + r.name + ")");
  }
}

// ---- UT3: hostile text ----
std::string baseText() {
  bool ok = false;
  return slurp(std::string(ARP_LAB_PATTERNS_DIR) + "/broken-chord-stabs.json", ok);
}
std::uint32_t lcg(std::uint32_t& s) { s = s * 1664525u + 1013904223u; return s >> 8; }

void testHostile() {
  const std::string base = baseText();
  check(arp::readUserPattern(base).ok, "UT3 the base text (lab/patterns/broken-chord-stabs.json) reads");
  // every strict prefix of a valid text is refused with a reason, never a crash
  int bad = 0;
  const std::size_t whole = base.find_last_not_of(" \n\r\t") + 1;   // up to the closing brace: that prefix is the whole object
  for (std::size_t n = 0; n < whole; ++n) {
    const UserPatternRead r = arp::readUserPattern(std::string_view(base).substr(0, n));
    if (r.ok || r.reason.empty()) ++bad;
  }
  check(bad == 0 && whole > 100, "UT3 truncated JSON: all " + std::to_string(whole) + " strict prefixes of a pattern file are refused, each with a reason");
  check(arp::readUserPattern(base.substr(0, base.size() / 2)).reason.find("truncated") != std::string::npos || arp::readUserPattern(base.substr(0, base.size() / 2)).reason.find("expected") != std::string::npos,
        "UT3 a truncated text's reason says what is wrong: \"" + arp::readUserPattern(base.substr(0, base.size() / 2)).reason + "\"");
  check(arp::readUserPattern("").reason.find("truncated") != std::string::npos, "UT3 the empty text is refused as truncated");
  // wrong types: every JSON type in every field of the pattern and of a step: accepted or refused, never a crash, and what is accepted is valid
  const char* types[] = {"null", "true", "false", "0", "-1", "1.5", "1e999", "\"x\"", "\"3\"", "\"\"", "[]", "[1,2]", "{}", "{\"a\":1}"};
  int tried = 0, invalid = 0;
  for (const char* t : types) {
    for (const char* f : {"length", "step_size", "step_unit", "name", "format"}) {
      const std::string text = "{\"format\":\"" + F + "\",\"" + f + "\":" + t + ",\"steps\":[{}]}";
      const UserPatternRead r = arp::readUserPattern(text);
      ++tried;
      if (r.ok ? !isValid(r.pattern) : r.reason.empty()) ++invalid;
    }
    for (const char* f : {"on", "tie", "vel", "gate", "step", "prob", "ratchet", "trig", "pick"}) {
      const std::string text = "{\"format\":\"" + F + "\",\"length\":2,\"steps\":[{\"" + f + "\":" + t + "}," + t + "]}";
      const UserPatternRead r = arp::readUserPattern(text);
      ++tried;
      if (r.ok ? !isValid(r.pattern) : r.reason.empty()) ++invalid;
    }
    const UserPatternRead top = arp::readUserPattern(t);
    ++tried;
    if (top.ok || top.reason.empty()) ++invalid;   // a bare value is never a pattern
  }
  check(invalid == 0, "UT3 wrong types: " + std::to_string(tried) + " texts with every JSON type in every field are read or refused with a reason, and what is read is valid");
  // huge numbers
  const std::string huge(60000, '9');
  const UserPatternRead h1 = arp::readUserPattern(steps("\"length\":1,\"steps\":[{\"vel\":" + huge + "}]"));
  const UserPatternRead h2 = arp::readUserPattern(steps("\"length\":1,\"steps\":[{\"vel\":0." + std::string(60000, '0') + "1e60005}]"));
  const UserPatternRead h3 = arp::readUserPattern(steps("\"length\":1,\"steps\":[{\"vel\":1e99999999999999999999999999,\"gate\":-1e99999999999999999999999999,\"prob\":1e-99999999999999999999999999}]"));
  const UserPatternRead h4 = arp::readUserPattern(steps("\"length\":1,\"steps\":[{\"vel\":-" + huge + ",\"trig\":18446744073709551616,\"step\":-9223372036854775809}]"));
  const UserPatternRead h5 = arp::readUserPattern(steps("\"length\":1,\"steps\":[{\"vel\":" + std::string(300, '9') + "}]"));   // finite, far over the range: clamps
  check(h1.ok && h1.pattern.steps[0].vel == 100 && h5.ok && h5.pattern.steps[0].vel == 200 && h2.ok && h2.pattern.steps[0].vel == 200 && h3.ok && h3.pattern.steps[0].vel == 100 && h3.pattern.steps[0].gate == 100 && h3.pattern.steps[0].prob == 0 &&
            h4.ok && h4.pattern.steps[0].vel == 100 && h4.pattern.steps[0].trig == 8 && h4.pattern.steps[0].step == -8,
        "UT3 huge numbers: a 300-digit integer clamps; a 60,000-digit one (past any double), an exponent past any integer and its negative take the default or zero; a value beyond 64 bits clamps; no overflow, no crash");
  // deep nesting, in each container kind, far past what the stack could take unbounded
  const std::string deepArr = nested(30000, "[", "]");   // under the size cap, so it is the NESTING that refuses
  std::string deepObj;
  for (int i = 0; i < 6000; ++i) deepObj += "{\"a\":";
  deepObj += "1" + nested(6000, "}", "");
  const UserPatternRead d1 = arp::readUserPattern(deepArr), d2 = arp::readUserPattern(deepObj), d3 = arp::readUserPattern(steps("\"x\":" + deepArr));
  check(!d1.ok && d1.reason.find("nesting") != std::string::npos && !d2.ok && d2.reason.find("nesting") != std::string::npos && !d3.ok && d3.reason.find("nesting") != std::string::npos,
        "UT3 deep nesting (30,000 arrays, 6,000 objects, and inside an unknown field) is refused as nesting, not crashed on: \"" + d1.reason + "\"");
  // long strings
  const UserPatternRead l1 = arp::readUserPattern(steps("\"name\":\"" + std::string(60000, 'n') + "\",\"note\":\"" + std::string(2000, 'z') + "\",\"steps\":[]"));
  check(l1.ok && l1.name == std::string(60, 'n'), "UT3 a 60,000-character name is read and cut to 60");
  const UserPatternRead l2 = arp::readUserPattern(steps("\"name\":\"" + std::string(70000, 'n') + "\",\"steps\":[]"));
  check(!l2.ok && l2.reason.find("limit") != std::string::npos, "UT3 a text over " + std::to_string(arp::kMaxUserPatternTextBytes) + " bytes is refused before parsing: \"" + l2.reason + "\"");
  // a long run of tokens: bounded memory by the input cap; many keys and elements
  std::string many = "{\"format\":\"" + F + "\",\"steps\":[";
  for (int i = 0; i < 20000; ++i) many += "[],";
  many += "[]]}";
  check(many.size() < arp::kMaxUserPatternTextBytes && arp::readUserPattern(many).ok, "UT3 20,000 stray array elements are read (steps past length are ignored)");
  // seeded fuzz: mutated and random texts never crash; what is accepted is valid; a refusal has a reason
  std::uint32_t seed = 0xC0FFEEu;
  int fuzzed = 0, fuzzBad = 0, fuzzOk = 0;
  const std::string alphabet = "{}[]\",:0123456789.eE+-truefalsnl \\u/\x01\xC3\xA9\xFF";
  for (int n = 0; n < 3000; ++n) {
    std::string t;
    if (n % 2 == 0) {
      t = base;
      const int edits = 1 + static_cast<int>(lcg(seed) % 4);
      for (int e = 0; e < edits; ++e) {
        const std::size_t at = lcg(seed) % t.size();
        switch (lcg(seed) % 3) {
          case 0: t[at] = alphabet[lcg(seed) % alphabet.size()]; break;
          case 1: t.erase(at, 1 + lcg(seed) % 6); break;
          default: t.insert(at, 1, alphabet[lcg(seed) % alphabet.size()]);
        }
        if (t.empty()) t = "{";
      }
    } else {
      const std::size_t len = lcg(seed) % 200;
      for (std::size_t i = 0; i < len; ++i) t.push_back(alphabet[lcg(seed) % alphabet.size()]);
    }
    const UserPatternRead r = arp::readUserPattern(t);
    ++fuzzed;
    if (r.ok) { ++fuzzOk; if (!isValid(r.pattern) || r.name.empty()) ++fuzzBad; }
    else if (r.reason.empty()) ++fuzzBad;
  }
  check(fuzzBad == 0 && fuzzOk > 100 && fuzzOk < fuzzed, "UT3 seeded fuzz: " + std::to_string(fuzzed) + " mutated or random texts (" + std::to_string(fuzzOk) + " still read): none crashes, every refusal has a reason, every reading is valid");
}

// ---- UT4: the remaining deliberate differences from the lab ----
void testDifferences() {
  // The lab's reader reads wrong-typed fields and the string pick "3" as the core does since D-067: those are ordinary UT1 known cases now.
  const auto f = arp::readUserPattern(steps("\"steps\":[]") + std::string(arp::kMaxUserPatternTextBytes, ' '));
  check(!f.ok, "UT4 a text over the size limit is refused (the lab has no limit)");
  const auto g = arp::readUserPattern(steps("\"x\":" + nested(40, "[", "]") + ",\"steps\":[]"));
  check(!g.ok && g.reason.find("nesting") != std::string::npos, "UT4 nesting over 32 levels is refused (the lab accepts it)");
  // where SPEC 4.6 is silent: a text with no steps[] is refused (the lab refuses it too, "no steps[]"); SPEC's "padded to length" could be read as all-padded
  const auto h = arp::readUserPattern(steps("\"length\":4"));
  check(!h.ok && h.reason == "no steps[]", "UT4 a text with no steps[] is refused as the lab refuses it (SPEC 4.6 does not say; reported)");
  // length present but not a finite number reads as 1 (the lab's rule), absent reads as the number of steps
  const auto i1 = arp::readUserPattern(steps("\"length\":\"x\",\"steps\":[{},{},{}]")), i2 = arp::readUserPattern(steps("\"steps\":[{},{},{}]")), i3 = arp::readUserPattern(steps("\"length\":null,\"steps\":[{},{},{}]"));
  check(i1.ok && i1.pattern.length == 1 && i2.ok && i2.pattern.length == 3 && i3.ok && i3.pattern.length == 1, "UT4 length: absent is the number of steps, present but not a number is 1");
  const auto j = arp::readUserPattern(steps("\"name\":\"\\u00a0\\u2003 hi \\u3000\",\"steps\":[]"));
  check(j.ok && j.name == "hi", "UT4 the name is trimmed with JavaScript's whitespace set (NBSP, em space, ideographic space)");
  const auto k = arp::readUserPattern(steps("\"name\":\"  \",\"steps\":[]")), k2 = arp::readUserPattern(steps("\"name\":7,\"steps\":[]")), k3 = arp::readUserPattern(steps("\"steps\":[]"));
  check(k.name == "Untitled" && k2.name == "Untitled" && k3.name == "Untitled", "UT4 a blank, non-string or absent name reads as \"Untitled\"");
  // a duplicate key: the last wins, as JSON.parse
  const auto m = arp::readUserPattern(steps("\"length\":3,\"length\":5,\"steps\":[{\"vel\":10,\"vel\":20}]"));
  check(m.ok && m.pattern.length == 5 && m.pattern.steps[0].vel == 20, "UT4 a duplicate key resolves to the last, as JSON.parse does");
}

// ---- UT5: round trips, and one validation ----
void testRoundTrip() {
  // write, read, write is byte-identical (names the reader could return; the lab's compact form: only fields off the defaults)
  const std::vector<std::string> names = {"Broken chord stabs", "a \"quoted\" \\ name", "tab\there\nnewline", "caf\xC3\xA9 \xE3\x83\x91\xE3\x82\xBF\xE3\x83\xBC\xE3\x83\xB3", "emoji \xF0\x9F\x98\x80 ok", "\x01\x1f ctl", std::string(60, 'x'), "Untitled"};
  std::uint32_t seed = 0xA11CEu;
  int n = 0, bad = 0;
  std::string firstBad;
  for (int round = 0; round < 200; ++round) {
    UserPattern p;
    p.length = 1 + static_cast<int>(lcg(seed) % 16);
    p.stepSize = static_cast<int>(lcg(seed) % 97) - 48;
    p.stepUnit = lcg(seed) % 2 ? arp::StepUnit::Degrees : arp::StepUnit::Semitones;
    for (int i = 0; i < p.length; ++i) {
      arp::PatternStep& s = p.steps[i];
      if (lcg(seed) % 3 == 0) s.on = false;
      if (lcg(seed) % 4 == 0) s.tie = true;
      if (lcg(seed) % 2) s.vel = static_cast<int>(lcg(seed) % 201);
      if (lcg(seed) % 3 == 0) s.gate = 1 + static_cast<int>(lcg(seed) % 200);
      if (lcg(seed) % 2) s.step = static_cast<int>(lcg(seed) % 17) - 8;
      if (lcg(seed) % 3 == 0) s.prob = static_cast<int>(lcg(seed) % 101);
      if (lcg(seed) % 4 == 0) s.ratchet = 1 + static_cast<int>(lcg(seed) % 4);
      if (lcg(seed) % 4 == 0) s.trig = static_cast<int>(lcg(seed) % 9);
      s.pick = static_cast<int>(lcg(seed) % 12);
    }
    const std::string& name = names[static_cast<std::size_t>(round) % names.size()];
    const std::string w1 = arp::writeUserPattern(p, name);
    const UserPatternRead r = arp::readUserPattern(w1);
    const std::string w2 = r.ok ? arp::writeUserPattern(r.pattern, r.name) : "";
    const std::string w3 = r.ok ? arp::writeUserPattern(r.pattern, r.name, kSaved) : "";
    ++n;
    if (!r.ok || w1 != w2 || r.name != name || !samePattern(r.pattern, arp::validatedUserPattern(p)) || w3.find("\"saved\": \"2026-11-29\"") == std::string::npos) {
      if (++bad == 1) firstBad = "round " + std::to_string(round) + (r.ok ? "" : ": " + r.reason);
    }
  }
  // The writer cuts the name as the reader does, so write(read(write(p, n))) == write(p, n) for ANY name, including ones the reader would trim or cut.
  const std::vector<std::string> odd = {"", "  ", "  padded  ", std::string(100, 'a'), std::string(59, 'a') + "\xF0\x9F\x98\x80x", std::string(59, 'a') + "\xF0\x9F\x98\x80",
                                        "\xE3\x80\x80x\xE3\x80\x80", "a\xFF" + std::string(70, 'b'), "\xC2\xA0\xC2\xA0", std::string(40, ' ') + "x" + std::string(40, ' '),
                                        std::string(59, 'a') + " b", std::string(58, 'a') + " \xF0\x9F\x98\x80", std::string(58, 'a') + "  b"};   // a cut that ends on whitespace is trimmed again
  int oddBad = 0;
  for (const std::string& nm : odd) {
    const std::string w1 = arp::writeUserPattern(UserPattern{}, nm);
    const UserPatternRead r1 = arp::readUserPattern(w1);
    if (!r1.ok || arp::writeUserPattern(r1.pattern, r1.name) != w1) ++oddBad;
  }
  check(oddBad == 0, "UT5 write, read, write is byte-identical for names the writer must trim, cut or repair (" + std::to_string(odd.size()) + " odd names)");
  check(bad == 0, "UT5 for names the reader returns as they are: write, read, write is byte-identical, and the pattern and name survive, over " + std::to_string(n) + " seeded patterns" + (bad ? " (first bad: " + firstBad + ")" : ""));
  // the canonical form's shape, once, in full: the default pattern
  const std::string def = arp::writeUserPattern(UserPattern{}, "Plain");
  std::string want = "{\n  \"format\": \"arp-user-pattern/1\",\n  \"name\": \"Plain\",\n  \"length\": 8,\n  \"step_size\": 12,\n  \"step_unit\": \"semitones\",\n  \"steps\": [\n";
  for (int i = 0; i < 8; ++i) want += std::string("    {}") + (i < 7 ? ",\n" : "\n");
  want += "  ]\n}";
  check(def == want, "UT5 the default pattern's canonical text is the lab's Export bytes (no `saved` without a date, plain steps as {}, no trailing newline)");
  // invalid UTF-8 in a name given to the writer comes out as U+FFFD, so the text is always valid and readable
  const std::string bad8 = arp::writeUserPattern(UserPattern{}, "a\xFF\xC0z");
  const UserPatternRead rb = arp::readUserPattern(bad8);
  check(rb.ok && rb.name == "a\xEF\xBF\xBD\xEF\xBF\xBDz", "UT5 invalid UTF-8 in a name given to the writer is written as U+FFFD: the output always reads");
  // one validation: a reading is what Core::setUserPattern keeps, for every readable known case
  bool found = false;
  const std::vector<Known> known = loadKnown(found);
  int checked = 0, differ = 0;
  for (const Known& k : known) {
    if (!k.ok) continue;
    const UserPatternRead r = arp::readUserPattern(k.text);
    arp::Core core;
    core.setUserPattern(r.pattern);
    ++checked;
    if (!samePattern(core.getUserPattern(), r.pattern)) ++differ;
  }
  check(checked > 100 && differ == 0, "UT5 a pattern read from text is exactly what Core::setUserPattern keeps (" + std::to_string(checked) + " readings through a core)");
  // and an out-of-range struct written then read is what setUserPattern would keep
  UserPattern wild;
  wild.length = 40; wild.stepSize = -500; wild.steps[3].vel = 900; wild.steps[3].pick = 77; wild.steps[3].ratchet = 0;
  const UserPatternRead rw = arp::readUserPattern(arp::writeUserPattern(wild, "wild"));
  arp::Core core2;
  core2.setUserPattern(wild);
  check(rw.ok && samePattern(rw.pattern, core2.getUserPattern()), "UT5 an out-of-range struct, written then read, is what setUserPattern keeps of it");
}

}  // namespace

void runUserPatternTextTests() {
  testKnownAnswers();
  testRules();
  testHostile();
  testDifferences();
  testRoundTrip();
}

}  // namespace arp_test
