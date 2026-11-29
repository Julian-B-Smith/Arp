// preset_load.h - load the factory presets into the SHIPPED core through its own parameter API (ROADMAP T-007 item 3, D-063).
//
// Input: the flat lines tools/gen_presets.py --flat writes from presets/factory/*.json, as the files say them (no interpretation):
//   preset <file stem>
//   v|a arp.<key> <integer>        a `values` / `absolute` entry (a non-integer is written `?`)
//   n   arp.<key> <name>           a `names` entry (the rest of the line, so a name may hold any character but a newline)
// Each preset is applied key by key with rnd::setParam, which CLAMPS into the key's legal range; the value is then read back with
// rnd::getParam and must be equal, so a clamped value is caught here and not silently played. Enum names are resolved ONLY through
// the core's own tables (kOrderNames, kRateNames, ...): a name the core does not hold, such as a rate alias, is refused. Every one of
// the 50 keys must be given exactly once, an enum only by name and a number only as a number. Used by arp_preset_check (the gate)
// and by arp_render (so what is heard is what ships).
#pragma once

#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <istream>
#include <string>
#include <vector>

#include "arp/randomize.h"
#include "arp/types.h"

namespace arp_test {

struct LoadedPreset {
  std::string id;      // the file stem
  arp::Settings settings;
  std::string error;   // empty = loaded with nothing clamped or refused
};

namespace detail {
struct Names { const char* const* p; std::size_t n; };
template <std::size_t N>
constexpr Names names(const char* const (&a)[N]) { return {a, N}; }

// The core's name table for an enum key, or {nullptr, 0} for a key that is a number.
inline Names enumNames(arp::rnd::ParamId id) {
  using P = arp::rnd::ParamId;
  switch (id) {
    case P::Order: return names(arp::kOrderNames);
    case P::Pattern: return names(arp::kPatternNames);
    case P::Rate: return names(arp::kRateNames);
    case P::RateMode: return names(arp::kRateModeNames);
    case P::StepUnit: return names(arp::kStepUnitNames);
    case P::Latch: return names(arp::kLatchNames);
    case P::VelMode: return names(arp::kVelModeNames);
    case P::Restart: return names(arp::kRestartNames);
    case P::Quantize: return names(arp::kQuantizeNames);
    case P::ScaleSource: return names(arp::kScaleSourceNames);
    case P::ChordUnit: return names(arp::kStepUnitNames);
    default: return {nullptr, 0};
  }
}

inline int idOfKey(const std::string& key) {
  for (int i = 0; i < arp::rnd::kParamCount; ++i)
    if (key == arp::rnd::paramName(static_cast<arp::rnd::ParamId>(i))) return i;
  return -1;
}

// All keys were read without a problem: apply them through the core's API and read each back. "" = loaded; else why not.
inline std::string apply(const std::int64_t* want, const bool* given, arp::Settings& out) {
  for (int i = 0; i < arp::rnd::kParamCount; ++i)
    if (!given[i]) return std::string("key ") + arp::rnd::paramName(static_cast<arp::rnd::ParamId>(i)) + " is missing";
  arp::Settings s;
  for (int i = 0; i < arp::rnd::kParamCount; ++i) {
    const auto pid = static_cast<arp::rnd::ParamId>(i);
    arp::rnd::setParam(s, pid, want[i]);
    const std::int64_t got = arp::rnd::getParam(s, pid);
    if (got != want[i]) return std::string("clamped: ") + arp::rnd::paramName(pid) + " " + std::to_string(want[i]) + " became " + std::to_string(got);
  }
  if (!arp::rnd::validSettings(s)) return "the loaded settings are not valid";
  out = s;
  return "";
}
}  // namespace detail

inline std::vector<LoadedPreset> loadPresets(std::istream& in) {
  std::vector<LoadedPreset> all;
  std::int64_t want[arp::rnd::kParamCount] = {};
  bool given[arp::rnd::kParamCount] = {};
  std::string error;
  auto close = [&]() {
    if (all.empty()) return;
    all.back().error = error.empty() ? detail::apply(want, given, all.back().settings) : error;
  };
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    if (line.rfind("preset ", 0) == 0) {
      close();
      all.push_back({line.substr(7), arp::Settings{}, ""});
      std::memset(given, 0, sizeof given);
      error.clear();
      continue;
    }
    if (all.empty() || !error.empty()) continue;   // the first problem of a preset is the one reported
    if (line.size() < 4 || line[1] != ' ' || (line[0] != 'v' && line[0] != 'a' && line[0] != 'n')) { error = "unreadable line: " + line; continue; }
    const std::size_t sp = line.find(' ', 2);
    if (sp == std::string::npos) { error = "unreadable line: " + line; continue; }
    const std::string full = line.substr(2, sp - 2), rest = line.substr(sp + 1);
    // horde's cascade key for Arp's `order` is `arp.order` (seq 10): a bare key is not one of ours.
    if (full.rfind("arp.", 0) != 0) { error = "unknown key " + full + " (no arp. prefix)"; continue; }
    const std::string key = full.substr(4);
    const int i = detail::idOfKey(key);
    if (i < 0) { error = "unknown key " + full; continue; }
    if (given[i]) { error = "key " + key + " given twice"; continue; }
    const detail::Names tbl = detail::enumNames(static_cast<arp::rnd::ParamId>(i));
    if (line[0] == 'n') {
      if (tbl.p == nullptr) { error = key + " is a number, given by name"; continue; }
      std::int64_t idx = -1;
      for (std::size_t j = 0; j < tbl.n; ++j) if (rest == tbl.p[j]) idx = static_cast<std::int64_t>(j);
      if (idx < 0) { error = "refused: '" + rest + "' is not a name the core holds for " + key; continue; }
      want[i] = idx;
    } else {
      if (tbl.p != nullptr) { error = key + " is an enum, given as a number"; continue; }
      char* end = nullptr;
      errno = 0;
      const long long v = std::strtoll(rest.c_str(), &end, 10);
      if (rest.empty() || *end != '\0' || errno != 0) { error = key + " is not an integer: '" + rest + "'"; continue; }
      want[i] = v;
    }
    given[i] = true;
  }
  close();
  return all;
}

}  // namespace arp_test
