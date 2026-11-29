// user_pattern_text.cpp - the reader and writer of `arp-user-pattern/1` (D-065). The contract, and why the core owns it, is in
// arp/user_pattern_text.h; this file is the how. Off the audio thread: it allocates freely.
//
// The JSON reader below is private to this file and bounded by construction: the input is capped before parsing, containers nest
// at most kMaxUserPatternDepth deep (the parser recurses; the cap is its stack bound), so no string can outgrow the input cap, and numbers
// never go through an overflowing integer path.
#if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__)
#error "arp user_pattern_text requires IEEE semantics (isfinite on parsed numbers): build without -ffast-math / -ffinite-math-only"
#endif

#include "arp/user_pattern_text.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <utility>
#include <vector>

namespace arp {
namespace {

#ifdef ARP_PLANTS
using Pl = UserTextPlants;
#define ARP_UTP(name) (pl.name)
#else
struct Pl {};
#define ARP_UTP(name) ((void)pl, false)
#endif

constexpr double kInt32Span = 1.0e9;       // under noValidate only: keeps the cast to int32 defined

// ---- UTF-8 ----
// Strict decode of one code point at s[i]: returns its byte length, or 0 when the bytes are not valid UTF-8 (overlong forms,
// surrogates and values above U+10FFFF included; JSON text and JavaScript strings cannot hold them).
int decodeUtf8(std::string_view s, std::size_t i, std::uint32_t& cp) {
  const auto b = [&](std::size_t k) { return static_cast<std::uint32_t>(static_cast<unsigned char>(s[k])); };
  const std::uint32_t c = b(i);
  const std::size_t left = s.size() - i;
  if (c < 0x80) { cp = c; return 1; }
  if (c >= 0xC2 && c <= 0xDF && left >= 2 && (b(i + 1) & 0xC0) == 0x80) { cp = ((c & 0x1F) << 6) | (b(i + 1) & 0x3F); return 2; }
  if (c >= 0xE0 && c <= 0xEF && left >= 3 && (b(i + 1) & 0xC0) == 0x80 && (b(i + 2) & 0xC0) == 0x80) {
    cp = ((c & 0x0F) << 12) | ((b(i + 1) & 0x3F) << 6) | (b(i + 2) & 0x3F);
    if (cp >= 0x800 && (cp < 0xD800 || cp > 0xDFFF)) return 3;
    return 0;
  }
  if (c >= 0xF0 && c <= 0xF4 && left >= 4 && (b(i + 1) & 0xC0) == 0x80 && (b(i + 2) & 0xC0) == 0x80 && (b(i + 3) & 0xC0) == 0x80) {
    cp = ((c & 0x07) << 18) | ((b(i + 1) & 0x3F) << 12) | ((b(i + 2) & 0x3F) << 6) | (b(i + 3) & 0x3F);
    if (cp >= 0x10000 && cp <= 0x10FFFF) return 4;
  }
  return 0;
}

int encodeUtf8(std::uint32_t cp, char* out) {
  if (cp < 0x80) { out[0] = static_cast<char>(cp); return 1; }
  if (cp < 0x800) { out[0] = static_cast<char>(0xC0 | (cp >> 6)); out[1] = static_cast<char>(0x80 | (cp & 0x3F)); return 2; }
  if (cp < 0x10000) {
    out[0] = static_cast<char>(0xE0 | (cp >> 12)); out[1] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out[2] = static_cast<char>(0x80 | (cp & 0x3F));
    return 3;
  }
  out[0] = static_cast<char>(0xF0 | (cp >> 18)); out[1] = static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
  out[2] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out[3] = static_cast<char>(0x80 | (cp & 0x3F));
  return 4;
}

// JavaScript's String.prototype.trim set (WhiteSpace and LineTerminator), so a name trims here as the lab trims it.
bool isJsSpace(std::uint32_t c) {
  return (c >= 0x09 && c <= 0x0D) || c == 0x20 || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 ||
         c == 0x202F || c == 0x205F || c == 0x3000 || c == 0xFEFF;
}

// ---- the JSON value tree ----
struct Value {
  enum class Kind : std::uint8_t { Null, Bool, Num, Str, Arr, Obj };
  Kind kind = Kind::Null;
  bool b = false;
  bool finite = true;        // Num: false when the text names a number too large for a double (JavaScript reads it as Infinity)
  double num = 0;
  std::string str;           // Str
  std::vector<std::string> keys;   // Obj: keys[k] names items[k]; a repeated key is resolved to the LAST, as JSON.parse does
  std::vector<Value> items;        // Arr elements, or Obj values
};

class Parser {
 public:
  Parser(std::string_view text, const Pl& plants) : s_(text), pl(plants) {}

  bool document(Value& out, std::string& why) {
    if (s_.size() >= 3 && s_.substr(0, 3) == "\xEF\xBB\xBF" && !ARP_UTP(noBomSkip)) i_ = 3;   // a byte-order mark: harmless, and the lab's file reader drops it too
    ok_ = value(out, 1);
    if (ok_) {
      ws();
      if (i_ != s_.size() && !ARP_UTP(trailingGarbageOk)) ok_ = fail("unexpected text after the JSON value");
    }
    if (!ok_) why = err_;
    return ok_;
  }

 private:
  std::string_view s_;
  const Pl& pl;
  std::size_t i_ = 0;
  bool ok_ = true;
  std::string err_;

  bool fail(const std::string& m) {
    if (err_.empty()) err_ = (i_ >= s_.size() ? "truncated JSON: the text ends inside a value" : m + " at byte " + std::to_string(i_));
    return false;
  }
  void ws() {
    while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\t' || s_[i_] == '\n' || s_[i_] == '\r')) ++i_;
  }
  bool eof() const { return i_ >= s_.size(); }

  bool value(Value& v, int depth) {
    ws();
    if (eof()) return fail("");
    const char c = s_[i_];
    if (c == '{') return object(v, depth);
    if (c == '[') return array(v, depth);
    if (c == '"') { v.kind = Value::Kind::Str; return string(v.str); }
    if (c == '-' || (c >= '0' && c <= '9')) return number(v);
    if (literal("true")) { v.kind = Value::Kind::Bool; v.b = true; return true; }
    if (literal("false")) { v.kind = Value::Kind::Bool; v.b = false; return true; }
    if (literal("null")) { v.kind = Value::Kind::Null; return true; }
    return fail("unexpected character");
  }
  bool literal(std::string_view word) {
    if (s_.substr(i_, word.size()) != word) return false;
    i_ += word.size();
    return true;
  }

  bool object(Value& v, int depth) {
    if (depth > kMaxUserPatternDepth && !ARP_UTP(noDepthLimit)) return fail("nesting deeper than " + std::to_string(kMaxUserPatternDepth) + " levels");
    v.kind = Value::Kind::Obj;
    ++i_;
    ws();
    if (!eof() && s_[i_] == '}') { ++i_; return true; }
    for (;;) {
      ws();
      if (eof() && ARP_UTP(eofClosesContainers)) return true;
      if (eof() || s_[i_] != '"') return fail("expected a string key");
      std::string key;
      if (!string(key)) return false;
      ws();
      if (eof() || s_[i_] != ':') return fail("expected ':'");
      ++i_;
      Value item;
      if (!value(item, depth + 1)) return false;
      v.keys.push_back(std::move(key));
      v.items.push_back(std::move(item));
      ws();
      if (eof() && ARP_UTP(eofClosesContainers)) return true;
      if (eof()) return fail("");
      if (s_[i_] == ',') { ++i_; continue; }
      if (s_[i_] == '}') { ++i_; return true; }
      return fail("expected ',' or '}'");
    }
  }
  bool array(Value& v, int depth) {
    if (depth > kMaxUserPatternDepth && !ARP_UTP(noDepthLimit)) return fail("nesting deeper than " + std::to_string(kMaxUserPatternDepth) + " levels");
    v.kind = Value::Kind::Arr;
    ++i_;
    ws();
    if (!eof() && s_[i_] == ']') { ++i_; return true; }
    for (;;) {
      ws();
      if (eof() && ARP_UTP(eofClosesContainers)) return true;
      Value item;
      if (!value(item, depth + 1)) return false;
      v.items.push_back(std::move(item));
      ws();
      if (eof() && ARP_UTP(eofClosesContainers)) return true;
      if (eof()) return fail("");
      if (s_[i_] == ',') { ++i_; continue; }
      if (s_[i_] == ']') { ++i_; return true; }
      return fail("expected ',' or ']'");
    }
  }

  // JSON number grammar exactly (no leading zeros, no '+', no bare '.'). The value is converted by strtod over a string this function
  // builds as <digits>e<exponent>: no decimal point, so the C locale's radix can never matter, and a saturated exponent still
  // converts correctly (to infinity or zero). strtod reports an overflow as infinity, never as undefined behaviour.
  bool number(Value& v) {
    const bool neg = s_[i_] == '-';
    if (neg) ++i_;
    if (eof()) return fail("");
    std::string digits;
    long fracLen = 0;
    if (s_[i_] == '0') {
      ++i_;
    } else if (s_[i_] >= '1' && s_[i_] <= '9') {
      while (!eof() && s_[i_] >= '0' && s_[i_] <= '9') digits.push_back(s_[i_++]);
    } else {
      return fail("invalid number");
    }
    if (!eof() && s_[i_] == '.') {
      ++i_;
      if (eof() || s_[i_] < '0' || s_[i_] > '9') return fail("invalid number");
      while (!eof() && s_[i_] >= '0' && s_[i_] <= '9') { digits.push_back(s_[i_++]); ++fracLen; }
    }
    long exp = 0;
    if (!eof() && (s_[i_] == 'e' || s_[i_] == 'E')) {
      ++i_;
      bool eneg = false;
      if (!eof() && (s_[i_] == '+' || s_[i_] == '-')) eneg = s_[i_++] == '-';
      if (eof() || s_[i_] < '0' || s_[i_] > '9') return fail("invalid number");
      while (!eof() && s_[i_] >= '0' && s_[i_] <= '9') { exp = exp * 10 + (s_[i_++] - '0'); if (exp > 1000000) exp = 1000000; }   // saturates: no overflow
      if (eneg) exp = -exp;
    }
    v.kind = Value::Kind::Num;
    std::size_t lead = 0;
    while (lead < digits.size() && digits[lead] == '0') ++lead;
    digits.erase(0, lead);
    double x = 0;
    if (!digits.empty()) {
      long e10 = exp - fracLen;
      if (e10 > 2000000) e10 = 2000000;     // beyond any double either way: the digits are at most 64 KB long
      if (e10 < -2000000) e10 = -2000000;
      x = std::strtod((digits + "e" + std::to_string(e10)).c_str(), nullptr);
    }
    v.num = neg ? -x : x;
    v.finite = std::isfinite(v.num);
    return true;
  }

  static int hexVal(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
  bool hex4(std::uint32_t& u) {
    if (s_.size() - i_ < 4) { i_ = s_.size(); return fail(""); }
    u = 0;
    for (int k = 0; k < 4; ++k) {
      const int h = hexVal(s_[i_ + static_cast<std::size_t>(k)]);
      if (h < 0) return fail("invalid \\u escape");
      u = u * 16 + static_cast<std::uint32_t>(h);
    }
    i_ += 4;
    return true;
  }
  static void put(std::string& out, std::uint32_t cp) {
    char buf[4];
    const int n = encodeUtf8(cp, buf);
    out.append(buf, static_cast<std::size_t>(n));
  }

  // s_[i_] is the opening quote.
  bool string(std::string& out) {
    out.clear();
    ++i_;
    for (;;) {
      if (eof()) return fail("");
      const unsigned char c = static_cast<unsigned char>(s_[i_]);
      if (c == '"') { ++i_; return true; }
      if (c < 0x20) return fail("control character in a string");
      if (c == '\\') {
        ++i_;
        if (eof()) return fail("");
        const char e = s_[i_++];
        switch (e) {
          case '"': put(out, '"'); break;
          case '\\': put(out, '\\'); break;
          case '/': put(out, '/'); break;
          case 'b': put(out, '\b'); break;
          case 'f': put(out, '\f'); break;
          case 'n': put(out, '\n'); break;
          case 'r': put(out, '\r'); break;
          case 't': put(out, '\t'); break;
          case 'u': {
            std::uint32_t u = 0;
            if (!hex4(u)) return false;
            // A lone surrogate (JSON.parse keeps it) has no UTF-8 form, so it is refused: a high half must be followed by an escaped low half.
            if (u >= 0xD800 && u <= 0xDBFF) {
              std::uint32_t lo = 0;
              if (s_.size() - i_ >= 2 && s_[i_] == '\\' && s_[i_ + 1] == 'u') {
                const std::size_t save = i_;
                i_ += 2;
                if (!hex4(lo)) return false;
                if (lo >= 0xDC00 && lo <= 0xDFFF) { u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00); put(out, u); break; }
                i_ = save;   // the second escape is not a low half: it is read on its own after the refusal below (or the plant)
              }
              if (!ARP_UTP(acceptLoneSurrogate)) return fail("lone surrogate in a \\u escape");
              u = 0xFFFD;
            } else if (u >= 0xDC00 && u <= 0xDFFF) {
              if (!ARP_UTP(acceptLoneSurrogate)) return fail("lone surrogate in a \\u escape");
              u = 0xFFFD;
            }
            put(out, u);
            break;
          }
          default: --i_; return fail("invalid escape");
        }
        continue;
      }
      if (c < 0x80) {
        out.push_back(static_cast<char>(c));
        ++i_;
        continue;
      }
      std::uint32_t cp = 0;
      const int n = decodeUtf8(s_, i_, cp);
      if (n == 0) {
        if (!ARP_UTP(noUtf8Check)) return fail("invalid UTF-8 in a string");
        out.push_back(static_cast<char>(c));
        ++i_;
        continue;
      }
      out.append(s_.substr(i_, static_cast<std::size_t>(n)));
      i_ += static_cast<std::size_t>(n);
    }
  }
};

const Value* member(const Value& obj, const char* key) {
  for (std::size_t k = obj.keys.size(); k-- > 0;)
    if (obj.keys[k] == key) return &obj.items[k];
  return nullptr;
}

// A number field, as setUserPattern's rules read it: round half up (JavaScript's Math.round), then clamp. Absent, null or of another
// type: the default. A number too large for a double: the default (what the lab does, since it reads Infinity as "not a number").
// Returns false only under the wrongTypeFatal plant.
bool numField(const Value* v, double lo, double hi, std::int32_t dflt, std::int32_t& out, const Pl& pl) {
  out = dflt;
  if (v == nullptr || v->kind == Value::Kind::Null) return true;
  if (v->kind != Value::Kind::Num) return !ARP_UTP(wrongTypeFatal);
  if (ARP_UTP(noValidate)) { lo = -kInt32Span; hi = kInt32Span; }
  double x = v->num;
  if (!v->finite) {
    if (!ARP_UTP(nonFiniteClamps)) return true;
    x = x < 0 ? lo : hi;
  }
  double r = std::floor(x);
  if (ARP_UTP(noRound)) r = std::trunc(x);
  else if (x - r >= 0.5) r += 1;
  out = static_cast<std::int32_t>(r < lo ? lo : r > hi ? hi : r);
  return true;
}
bool boolField(const Value* v, bool dflt, bool& out, const Pl& pl) {
  out = dflt;
  if (v == nullptr || v->kind == Value::Kind::Null) return true;
  if (v->kind != Value::Kind::Bool) return !ARP_UTP(wrongTypeFatal);
  out = v->b;
  return true;
}

// SPEC 4.6's pick encoding: "order" | "low" | "high" | "chord" | an integer 1..8; anything else is order. (The lab also reads the
// STRINGS "1".."8" as numbers; SPEC says "anything else", so here they are order.)
std::int32_t pickOf(const Value* v, const Pl& pl) {
  if (v == nullptr) return kPickOrder;
  if (v->kind == Value::Kind::Str) {
    if (v->str == "low") return kPickLow;
    if (v->str == "high") return kPickHigh;
    if (v->str == "chord") return kPickChord;
    if (ARP_UTP(pickStringDigits) && v->str.size() == 1 && v->str[0] >= '1' && v->str[0] <= '8') return v->str[0] - '0';
    return kPickOrder;
  }
  if (v->kind == Value::Kind::Num && v->finite && v->num == std::floor(v->num) && v->num >= 1 && v->num <= 8) return static_cast<std::int32_t>(v->num);
  return kPickOrder;
}

// The end of s[a, b) with trailing JavaScript whitespace removed (s is valid UTF-8, or at worst a lone byte the walk-back treats as a character).
std::size_t trimmedEnd(std::string_view s, std::size_t a, std::size_t b) {
  while (b > a) {
    std::size_t k = b - 1;
    while (k > a && (static_cast<unsigned char>(s[k]) & 0xC0) == 0x80) --k;
    std::uint32_t cp = 0;
    if (decodeUtf8(s, k, cp) == 0 || !isJsSpace(cp)) break;
    b = k;
  }
  return b;
}

// The name as the lab keeps it: trimmed (JavaScript's trim set), then cut to 60 UTF-16 units (a cut that would fall inside a surrogate
// pair drops the pair, as the lab's cutName drops the orphaned high half), "Untitled" when nothing is left. The READER and the WRITER both
// apply it, so write(read(write(p, n))) == write(p, n) for every n. `s` must be valid UTF-8 (the reader validated it, the writer repairs it).
std::string cutName(std::string_view s, const Pl& pl) {
  std::size_t a = 0, b = s.size();
  for (std::uint32_t cp = 0; a < b;) {
    const int n = decodeUtf8(s, a, cp);
    if (n == 0 || !isJsSpace(cp)) break;
    a += static_cast<std::size_t>(n);
  }
  b = trimmedEnd(s, a, b);
  std::string out;
  int units = 0;
  for (std::size_t k = a; k < b;) {
    std::uint32_t cp = 0;
    int n = decodeUtf8(s, k, cp);
    if (n == 0) n = 1;   // only reachable under the noUtf8Check plant
    units += cp >= 0x10000 ? 2 : 1;
    if (units > kMaxUserPatternNameUnits && !ARP_UTP(noNameCap)) {
      if (ARP_UTP(splitSurrogatePair) && cp >= 0x10000 && units == kMaxUserPatternNameUnits + 1) out += "\xEF\xBF\xBD";   // plant: half a pair kept as a stand-in
      break;
    }
    out.append(s.substr(k, static_cast<std::size_t>(n)));
    k += static_cast<std::size_t>(n);
  }
  out.resize(trimmedEnd(out, 0, out.size()));   // a cut can land just after whitespace: trim again, so cutName(cutName(x)) == cutName(x)
  return out.empty() ? "Untitled" : out;
}

// At most `max` bytes of a valid UTF-8 string, cut on a character boundary, for a refusal's reason.
std::string_view headOf(std::string_view s, std::size_t max) {
  if (s.size() <= max) return s;
  while (max > 0 && (static_cast<unsigned char>(s[max]) & 0xC0) == 0x80) --max;
  return s.substr(0, max);
}

void refuse(UserPatternRead& r, const std::string& why) {
  r = UserPatternRead{};
  r.reason = why;
}

UserPatternRead readImpl(std::string_view text, const Pl& pl) {
  UserPatternRead r;
  if (text.size() > kMaxUserPatternTextBytes && !ARP_UTP(noInputCap)) {
    refuse(r, "the text is " + std::to_string(text.size()) + " bytes, over the " + std::to_string(kMaxUserPatternTextBytes) + "-byte limit");
    return r;
  }
  Value root;
  std::string why;
  if (!Parser(text, pl).document(root, why)) { refuse(r, why); return r; }
  if (root.kind != Value::Kind::Obj) { refuse(r, "not a pattern file: the top level is not an object"); return r; }

  const Value* fmt = member(root, "format");
  if (!ARP_UTP(acceptAnyFormat) && (fmt == nullptr || fmt->kind != Value::Kind::Str || fmt->str != kUserPatternFormat)) {
    const std::string shown = fmt == nullptr ? "(none)" : fmt->kind == Value::Kind::Str ? "\"" + std::string(headOf(fmt->str, 40)) + "\"" : "(not a string)";
    refuse(r, "unsupported format " + shown + "; this reader reads " + kUserPatternFormat);
    return r;
  }
  if (ARP_UTP(unknownFieldFatal)) {
    for (const std::string& k : root.keys)
      if (k != "format" && k != "name" && k != "length" && k != "step_size" && k != "step_unit" && k != "steps") {
        refuse(r, "unknown field \"" + std::string(headOf(k, 40)) + "\"");
        return r;
      }
  }
  const Value* steps = member(root, "steps");
  if (steps == nullptr || steps->kind != Value::Kind::Arr) { refuse(r, "no steps[]"); return r; }

  UserPattern raw;
  const Value* len = member(root, "length");
  std::int32_t stepCount = 0;
  const std::size_t have = steps->items.size();
  stepCount = have > static_cast<std::size_t>(kMaxUserSteps) ? kMaxUserSteps : have == 0 ? 1 : static_cast<std::int32_t>(have);
  if (ARP_UTP(lengthFromSteps) || len == nullptr) {
    raw.length = stepCount;
  } else if (!numField(len, 1, kMaxUserSteps, 1, raw.length, pl)) {
    refuse(r, "length is not a number");
    return r;
  }
  if (!numField(member(root, "step_size"), -48, 48, raw.stepSize, raw.stepSize, pl)) { refuse(r, "step_size is not a number"); return r; }
  const Value* unit = member(root, "step_unit");
  raw.stepUnit = unit != nullptr && unit->kind == Value::Kind::Str && unit->str == "degrees" ? StepUnit::Degrees : StepUnit::Semitones;

  const PatternStep dflt;
  for (std::int32_t i = 0; i < raw.length && i < kMaxUserSteps; ++i) {
    PatternStep& d = raw.steps[i];
    d = dflt;
    if (static_cast<std::size_t>(i) >= have) {   // padded with the step defaults
      if (ARP_UTP(noPad)) d.on = false;
      continue;
    }
    const Value& sv = steps->items[static_cast<std::size_t>(i)];
    if (sv.kind != Value::Kind::Obj) continue;   // not an object: the plain step (as the lab reads a step with no fields)
    bool ok = boolField(member(sv, "on"), dflt.on, d.on, pl) && boolField(member(sv, "tie"), dflt.tie, d.tie, pl) &&
              numField(member(sv, "vel"), 0, 200, dflt.vel, d.vel, pl) && numField(member(sv, "gate"), 1, 200, dflt.gate, d.gate, pl) &&
              numField(member(sv, "step"), -8, 8, dflt.step, d.step, pl) && numField(member(sv, "prob"), 0, 100, dflt.prob, d.prob, pl) &&
              numField(member(sv, "ratchet"), 1, 4, dflt.ratchet, d.ratchet, pl) && numField(member(sv, "trig"), 0, 8, dflt.trig, d.trig, pl);
    if (!ok) { refuse(r, "step " + std::to_string(i + 1) + " has a field of the wrong type"); return r; }
    d.pick = pickOf(member(sv, "pick"), pl);
  }
  r.pattern = ARP_UTP(noValidate) ? raw : validatedUserPattern(raw);
  const Value* nm = member(root, "name");
  r.name = nm != nullptr && nm->kind == Value::Kind::Str ? cutName(nm->str, pl) : "Untitled";
  r.ok = true;
  return r;
}

// ---- the writer ----
void appendJsonString(std::string& out, std::string_view s, const Pl& pl) {
  out.push_back('"');
  for (std::size_t i = 0; i < s.size();) {
    std::uint32_t cp = 0;
    const int n = decodeUtf8(s, i, cp);
    if (n == 0) { out += "\xEF\xBF\xBD"; ++i; continue; }   // invalid bytes: U+FFFD, so the output is always valid UTF-8
    i += static_cast<std::size_t>(n);
    if (ARP_UTP(writeNoEscape)) { out.append(s.substr(i - static_cast<std::size_t>(n), static_cast<std::size_t>(n))); continue; }
    switch (cp) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\b': out += "\\b"; break;
      case '\f': out += "\\f"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (cp < 0x20) {
          static const char hex[] = "0123456789abcdef";   // lower case, as JSON.stringify writes it
          out += "\\u00";
          out.push_back(hex[cp >> 4]);
          out.push_back(hex[cp & 15]);
        } else {
          out.append(s.substr(i - static_cast<std::size_t>(n), static_cast<std::size_t>(n)));
        }
    }
  }
  out.push_back('"');
}

// `s` with every invalid UTF-8 byte replaced by U+FFFD, so what is written is always valid text and cutName's precondition holds.
std::string repaired(std::string_view s) {
  std::string o;
  for (std::size_t i = 0; i < s.size();) {
    std::uint32_t cp = 0;
    const int n = decodeUtf8(s, i, cp);
    if (n == 0) { o += "\xEF\xBF\xBD"; ++i; } else { o.append(s.substr(i, static_cast<std::size_t>(n))); i += static_cast<std::size_t>(n); }
  }
  return o;
}

std::string writeImpl(const UserPattern& in, std::string_view name, std::string_view saved, const Pl& pl) {
  UserPattern p = ARP_UTP(writeNoValidate) ? in : validatedUserPattern(in);
  if (p.length > kMaxUserSteps) p.length = kMaxUserSteps;   // only under writeNoValidate: the loop below must not index past the steps array
  if (p.length < 1) p.length = 1;
  const PatternStep dflt;
  std::string out = "{\n  \"format\": ";
  appendJsonString(out, kUserPatternFormat, pl);
  out += ",\n  \"name\": ";
  appendJsonString(out, cutName(repaired(name), pl), pl);
  if (!saved.empty()) { out += ",\n  \"saved\": "; appendJsonString(out, saved, pl); }
  out += ",\n  \"length\": " + std::to_string(p.length);
  out += ",\n  \"step_size\": " + std::to_string(p.stepSize);
  out += p.stepUnit == StepUnit::Degrees ? ",\n  \"step_unit\": \"degrees\"" : ",\n  \"step_unit\": \"semitones\"";
  out += ",\n  \"steps\": [";
  for (std::int32_t i = 0; i < p.length; ++i) {
    const PatternStep& s = p.steps[i];
    out += i == 0 ? "\n    " : ",\n    ";
    std::string body;
    const auto add = [&](const char* key, const std::string& val) {
      body += body.empty() ? "\n      \"" : ",\n      \"";
      body += key;
      body += "\": " + val;
    };
    const bool all = ARP_UTP(writeAllFields);
    if (all || s.on != dflt.on) add("on", s.on ? "true" : "false");
    if (all || s.tie != dflt.tie) add("tie", s.tie ? "true" : "false");
    if (all || s.vel != dflt.vel) add("vel", std::to_string(s.vel));
    if (all || s.gate != dflt.gate) add("gate", std::to_string(s.gate));
    if (all || s.step != dflt.step) add("step", std::to_string(s.step));
    if (all || s.prob != dflt.prob) add("prob", std::to_string(s.prob));
    if (all || s.ratchet != dflt.ratchet) add("ratchet", std::to_string(s.ratchet));
    if (all || s.trig != dflt.trig) add("trig", std::to_string(s.trig));
    if (all || s.pick != dflt.pick) {
      const std::int32_t k = s.pick;
      add("pick", k == kPickLow ? "\"low\"" : k == kPickHigh ? "\"high\"" : k == kPickChord ? "\"chord\"" : k == kPickOrder ? "\"order\"" : std::to_string(k));
    }
    out += body.empty() ? "{}" : "{" + body + "\n    }";
  }
  out += "\n  ]\n}";
  return out;
}

// On the READ path an allocation failure is a refusal, not an exception through the host's call (the text is capped, but memory can still run out).
// The writer is not guarded: a huge name can still throw std::bad_alloc from it.
UserPatternRead guarded(std::string_view text, const Pl& pl) {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(_CPPUNWIND)   // `try` does not compile under -fno-exceptions
  try {
    return readImpl(text, pl);
  } catch (const std::bad_alloc&) {
    UserPatternRead r;
    r.reason = "out of memory while reading the text";
    return r;
  }
#else
  return readImpl(text, pl);
#endif
}

}  // namespace

UserPatternRead readUserPattern(std::string_view text) { return guarded(text, Pl{}); }
std::string writeUserPattern(const UserPattern& pattern, std::string_view name, std::string_view saved) { return writeImpl(pattern, name, saved, Pl{}); }
#ifdef ARP_PLANTS
UserPatternRead readUserPattern(std::string_view text, const UserTextPlants& plants) { return guarded(text, plants); }
std::string writeUserPattern(const UserPattern& pattern, std::string_view name, std::string_view saved, const UserTextPlants& plants) {
  return writeImpl(pattern, name, saved, plants);
}
#endif

}  // namespace arp
