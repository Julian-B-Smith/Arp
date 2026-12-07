// preset_phrase.h - the shared phrase the factory presets are played over: ONE definition, used by the listening renders (render.cpp) and the
// preset goldens (goldens.cpp, D-068), so what was heard is what is pinned.
//
// The phrase (docs/design/factory-presets.md, ruled D-063): a held C minor seventh chord (C3 Eb3 G3 Bb3) for two bars, a re-strike, then a dyad
// (C3 G3) for one bar, 120 BPM in 4/4, horde's song scale C natural minor. C4 = key 60, so C3 = key 48. The chord is pressed out of order
// (G, C, Bb, Eb) so `played` differs from `up` (D-064).
//
// Time is given in beats and turned into samples for ANY sample rate by phraseNotes(), with exactly the arithmetic of the renderer's
// Scenario::at / hold: the presses sit 16 samples BEFORE their beat and two samples apart, so every key is held when the grid step on that beat is
// evaluated (restart `chord` anchors on the first grid step at or after the press) and the press order is the order of the list.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace arp_test {

constexpr double kPhraseBpm = 120;
constexpr double kPhraseBeats = 19;                 // the played length; the renderer adds a tail for the release to ring out
constexpr std::uint16_t kPhraseScaleMask = 0x5AD;   // C natural minor, root-relative (degrees 0 2 3 5 7 8 10); root 0

struct PhraseHold { double on, off; int n; int keys[4]; const char* label; };
constexpr PhraseHold kPhraseHolds[] = {
    {0, 7.75, 4, {55, 48, 58, 51}, "chord, two bars"},   // released just before beat 8, so the re-strike is a new gesture
    {8, 12, 4, {55, 48, 58, 51}, "chord struck again"},
    {14, 18, 2, {48, 55, 0, 0}, "two notes"},
};

struct PhraseNote { std::int64_t on, off; int key, vel; std::int64_t id; };   // one key the player holds, in samples at the rate asked for

inline std::int64_t phraseSample(double beat, int sr) { return std::llround(beat * 60.0 / kPhraseBpm * sr); }

inline std::vector<PhraseNote> phraseNotes(int sr, int vel = 100) {
  std::vector<PhraseNote> out;
  std::int64_t id = 1;
  for (const PhraseHold& h : kPhraseHolds)
    for (int i = 0; i < h.n; ++i) {
      const std::int64_t t = std::max<std::int64_t>(0, phraseSample(h.on, sr) - 16 + 2 * i);
      out.push_back({t, std::max(phraseSample(h.off, sr), t + 1), h.keys[i], vel, id++});
    }
  return out;
}

}  // namespace arp_test
