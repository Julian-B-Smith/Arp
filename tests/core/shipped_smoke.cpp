// shipped_smoke.cpp - links the SHIPPED library (core/ target `arp_core`, built WITHOUT ARP_PLANTS) and
// proves it works as shipped: no plant switches exist in it, and a small session keeps N1.
// It must not include anything from the plant-enabled test build: `Core` has a different layout there.
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "arp/core.h"
#include "arp/randomize.h"
#include "arp/user_pattern_text.h"

int main() {
  using namespace arp;
  if (plantsCompiledIntoLibrary()) { std::puts("FAIL  the shipped library was built with ARP_PLANTS"); return 1; }
  Core core;
  if (!core.prepare(48000, 256)) { std::puts("FAIL  prepare refused"); return 1; }
  int ons = 0, offs = 0;
  for (int b = 0; b < 2000; ++b) {
    Block blk;
    blk.n = 256;
    blk.settings.enabled = true;
    blk.settings.gate = 150;
    blk.transport.playing = true;
    blk.transport.hasBeats = true;
    blk.transport.hasRep = true;
    blk.transport.rep = I128::mul(static_cast<std::int64_t>(b) * 256 * 120000 * kTpq, 1);   // 120 bpm: inc = 120000 * TPQ posNum per sample (exact, D cancels)
    blk.transport.hasTempo = true;
    blk.transport.tempo = 120;
    std::vector<Event> in;
    if (b == 0 || b == 1200) {
      for (int k : {60, 64, 67}) {
        Event e; e.type = EventType::NoteOn; e.key = k; e.vel = 100; e.ref.id = k + (b == 0 ? 0 : 1000); e.offset = 3; in.push_back(e);
      }
    }
    if (b == 1000 || b == 1800) {
      for (int k : {60, 64, 67}) {
        Event e; e.type = EventType::NoteOff; e.ref.id = k + (b == 1000 ? 0 : 1000); e.offset = 5; in.push_back(e);
      }
    }
    blk.in = std::span<const Event>(in.data(), in.size());
    for (const Event& e : core.process(blk)) { ons += e.type == EventType::NoteOn; offs += e.type == EventType::NoteOff; }
  }
  for (const Event& e : core.reset()) offs += e.type == EventType::NoteOff;
  const bool ok = ons > 50 && ons == offs && core.counters().offsLost == 0;
  std::printf("%s  shipped library: %d NoteOns, %d NoteOffs, no plants compiled in\n", ok ? "PASS" : "FAIL", ons, offs);
  // SPEC 15: randomize links from the shipped files alone, and returns valid, repeatable settings.
  Settings s;
  s.enabled = true;
  rnd::Request q;
  q.chaosPm = 1000;
  q.seed = 7;
  int valid = 0, same = 0;
  for (std::uint32_t k = 0; k < 64; ++k) {
    q.click = k;
    const rnd::Result a = rnd::randomize(s, q), b = rnd::randomize(s, q);
    valid += rnd::validSettings(a.settings) && a.emptyPicks == 0;
    same += a.settings == b.settings;
    s = a.settings;
  }
  const bool rok = valid == 64 && same == 64;
  std::printf("%s  shipped randomize: 64 chained calls, %d valid, %d repeatable\n", rok ? "PASS" : "FAIL", valid, same);
  // D-065: the user pattern's text links from the shipped files alone: a pattern written, read back and written again is byte-identical.
  UserPattern up;
  up.length = 3;
  up.steps[1].pick = kPickChord;
  up.steps[2].on = false;
  const std::string t1 = writeUserPattern(up, "Smoke");
  const UserPatternRead rr = readUserPattern(t1);
  const bool tok = rr.ok && rr.name == "Smoke" && rr.pattern.length == 3 && rr.pattern.steps[1].pick == kPickChord && writeUserPattern(rr.pattern, rr.name) == t1 &&
                   !readUserPattern("{\"format\":\"other\",\"steps\":[]}").ok;
  std::printf("%s  shipped user-pattern text: written, read back, written again byte-identical (%zu bytes), a foreign format refused\n", tok ? "PASS" : "FAIL", t1.size());
  return ok && rok && tok ? 0 : 1;
}
