// preset_check.cpp - the `core` rule of the preset gate (tools/gen_presets.py, D-063): load every factory preset into the SHIPPED core
// (no ARP_PLANTS) through its own parameter API and report each one. The loader is preset_load.h.
//
//   arp_preset_check <flat file from tools/gen_presets.py --flat>
//
// Prints `PASS  <id>: ...` or `FAIL  <id>: <why>` per preset; exit 0 only if every preset loaded with nothing clamped or refused
// (and at least one was given: an empty input is not a pass).
#include <cstdio>
#include <fstream>

#include "arp/core.h"
#include "preset_load.h"

int main(int argc, char** argv) {
  if (argc != 2) { std::puts("usage: arp_preset_check <flat presets file>"); return 2; }
  if (arp::plantsCompiledIntoLibrary()) { std::puts("FAIL  the library was built with ARP_PLANTS: not the shipped core"); return 1; }
  std::ifstream f(argv[1]);
  if (!f) { std::printf("FAIL  cannot read %s\n", argv[1]); return 1; }
  const auto presets = arp_test::loadPresets(f);
  int bad = presets.empty() ? 1 : 0;
  if (presets.empty()) std::puts("FAIL  no presets in the input");
  for (const auto& p : presets) {
    if (p.error.empty()) {
      std::printf("PASS  %s: %d keys loaded through setParam, each read back equal\n", p.id.c_str(), arp::rnd::kParamCount);
    } else {
      std::printf("FAIL  %s: %s\n", p.id.c_str(), p.error.c_str());
      ++bad;
    }
  }
  return bad == 0 ? 0 : 1;
}
