// arp/blend.h - the stochastic pattern blend (docs/design/morph-blend.md, ROADMAP T-007; D-055, D-056). Everything in this file exists only under
// ARP_BLEND, a compile-time flag that defaults OFF: a core built without it has none of these types, fields or code, and its output is byte-identical to
// the core before the blend. Pure data and pure functions here; the state machine that uses them is in core.cpp.
//
// The idea (design section 1): a step can hold alternatives with chances. A pattern is a stack of LAYERS (a bank id, or an inline user pattern), each with
// a share in millionths; at a step every layer offers its own step, identical offers merge, and one is drawn with a chance equal to its summed share.
#pragma once

#include "arp/types.h"   // first: it gives ARP_BLEND its default

#if ARP_BLEND

#include <array>
#include <cstdint>
#include <span>

#include "arp/bank_data.h"
#include "arp/blend_e.h"
#include "arp/draw.h"
#include "arp/pattern.h"
#include "arp/types.h"

namespace arp {

inline constexpr int kMaxCorners = 4;
inline constexpr int kMaxCornerLayers = 16;
inline constexpr int kMaxBlendLayers = kMaxSetEntries * kMaxCornerLayers;   // 64: the stack the operator builds before it merges
inline constexpr int kLayerSteps = kMaxUserSteps;                          // an inline layer's steps; every bank pattern fits too (asserted below)
inline constexpr std::int32_t kShareOne = 1000000;                         // shares and weights are millionths
inline constexpr std::int64_t kMaxLookAhead = 63;                          // design 4.4: a flattened pattern has no source to read, so the tie look-ahead is capped

// A step in 8 bytes (8-bit fields), so a corner's slot holds what the budget can hold, not 16 full PatternSteps per layer. Validated ranges all fit.
struct PackedStep {
  std::uint8_t flags = 1;   // bit 0 on, bit 1 tie
  std::uint8_t vel = 100, gate = 100;
  std::int8_t step = 0;
  std::uint8_t prob = 100, ratchet = 1, trig = 0, pick = 0;
  friend constexpr bool operator==(const PackedStep&, const PackedStep&) = default;
};
constexpr PackedStep pack(const PatternStep& p) {
  PackedStep s;
  s.flags = static_cast<std::uint8_t>((p.on ? 1 : 0) | (p.tie ? 2 : 0));
  s.vel = static_cast<std::uint8_t>(p.vel);
  s.gate = static_cast<std::uint8_t>(p.gate);
  s.step = static_cast<std::int8_t>(p.step);
  s.prob = static_cast<std::uint8_t>(p.prob);
  s.ratchet = static_cast<std::uint8_t>(p.ratchet);
  s.trig = static_cast<std::uint8_t>(p.trig);
  s.pick = static_cast<std::uint8_t>(p.pick);
  return s;
}
constexpr PatternStep unpack(const PackedStep& s) {
  PatternStep p;
  p.on = (s.flags & 1) != 0;
  p.tie = (s.flags & 2) != 0;
  p.vel = s.vel;
  p.gate = s.gate;
  p.step = s.step;
  p.prob = s.prob;
  p.ratchet = s.ratchet;
  p.trig = s.trig;
  p.pick = s.pick;
  return p;
}

// A step's CANONICAL content (design 4.1): what it plays, with its pitch offset as `step * step_size` in its pattern's unit, so two layers that differ
// only in how they spell an offset (or in the unit of a zero one) offer the SAME alternative. Two 32-bit words, so equality is two compares.
struct Canon {
  std::uint32_t a = 0, b = 0;
  friend constexpr bool operator==(const Canon&, const Canon&) = default;
};
constexpr Canon canonOf(const PackedStep& s, std::int32_t size, StepUnit unit) {
  const std::int32_t off = static_cast<std::int32_t>(s.step) * size;   // |off| <= 8 * 48
  const std::uint32_t u = off != 0 && unit == StepUnit::Degrees ? 1u : 0u;   // a zero offset has no unit: the same content whatever the pattern's
  Canon c;
  c.a = static_cast<std::uint32_t>(s.flags) | (static_cast<std::uint32_t>(s.vel) << 8) | (static_cast<std::uint32_t>(s.gate) << 16) | (static_cast<std::uint32_t>(s.prob) << 24);
  c.b = (static_cast<std::uint32_t>(off) & 0xFFFFu) | (u << 16) | (static_cast<std::uint32_t>(s.ratchet) << 17) | (static_cast<std::uint32_t>(s.trig) << 20) | (static_cast<std::uint32_t>(s.pick) << 24);
  return c;
}
// A 32-bit fold of the content: what the race draws on (design 4.2), so a corner's identity never enters the draw. Alternatives are merged by Canon
// equality, never by this key alone: two contents can share a key.
constexpr std::uint32_t canonKey(const Canon& c) { return mulberry32Once(mulberry32Once(c.a) ^ c.b); }
// The canonical step back as a PatternStep whose `step` IS the offset (the caller reads it with a step size of 1), and its unit.
constexpr PatternStep stepOfCanon(const Canon& c) {
  PatternStep p;
  p.on = (c.a & 1u) != 0;
  p.tie = (c.a & 2u) != 0;
  p.vel = static_cast<std::int32_t>((c.a >> 8) & 0xFFu);
  p.gate = static_cast<std::int32_t>((c.a >> 16) & 0xFFu);
  p.prob = static_cast<std::int32_t>(c.a >> 24);
  p.step = static_cast<std::int16_t>(c.b & 0xFFFFu);
  p.ratchet = static_cast<std::int32_t>((c.b >> 17) & 7u);
  p.trig = static_cast<std::int32_t>((c.b >> 20) & 15u);
  p.pick = static_cast<std::int32_t>((c.b >> 24) & 15u);
  return p;
}
constexpr StepUnit unitOfCanon(const Canon& c) { return ((c.b >> 16) & 1u) != 0 ? StepUnit::Degrees : StepUnit::Semitones; }

// The content of one layer, packed, with what the audio thread would otherwise recompute: each step's content key, the layer's fold (identical layers
// merge: equal folds are then compared exactly) and `plays` (design 4.6: SPEC 4.8's static count of the steps that play). Built OFF the audio thread
// for an inline layer, at compile time for a bank pattern.
struct LayerBody {
  std::uint8_t len = 1;
  std::int8_t stepSize = 12;
  StepUnit unit = StepUnit::Semitones;
  std::uint8_t plays = 0;
  std::uint32_t fold = 0;
  PackedStep steps[kLayerSteps];
  std::uint32_t keys[kLayerSteps]{};
};
constexpr LayerBody makeBody(std::int32_t len, std::int32_t size, StepUnit unit, const PatternStep* steps) {
  LayerBody b;
  b.len = static_cast<std::uint8_t>(len);
  b.stepSize = static_cast<std::int8_t>(size);
  b.unit = unit;
  std::uint32_t h = mulberry32Once(static_cast<std::uint32_t>(len) | ((static_cast<std::uint32_t>(b.stepSize) & 0xFFu) << 8) | (unit == StepUnit::Degrees ? 1u << 16 : 0u));
  int plays = 0;
  for (int i = 0; i < len; ++i) {
    const PackedStep s = pack(steps[i]);
    b.steps[i] = s;
    b.keys[i] = canonKey(canonOf(s, size, unit));
    plays += (s.flags & 3) == 1 && s.pick == kPickOrder;   // on, not a tie, order pick: SPEC 4.8
    const std::uint32_t w0 = s.flags | (static_cast<std::uint32_t>(s.vel) << 8) | (static_cast<std::uint32_t>(s.gate) << 16) | ((static_cast<std::uint32_t>(s.step) & 0xFFu) << 24);
    const std::uint32_t w1 = s.prob | (static_cast<std::uint32_t>(s.ratchet) << 8) | (static_cast<std::uint32_t>(s.trig) << 16) | (static_cast<std::uint32_t>(s.pick) << 24);
    h = mulberry32Once(mulberry32Once(h ^ w0) ^ w1);
  }
  b.plays = static_cast<std::uint8_t>(plays);
  b.fold = h;
  return b;
}
constexpr std::array<LayerBody, kBankCount> makeBankBodies() {
  std::array<LayerBody, kBankCount> v{};
  for (int i = 0; i < kBankCount; ++i) v[static_cast<std::size_t>(i)] = makeBody(kBank[i].length, kBank[i].stepSize, kBank[i].stepUnit, kBank[i].steps);
  return v;
}
constexpr bool bankFitsLayers() {
  for (int i = 0; i < kBankCount; ++i)
    if (kBank[i].length < 1 || kBank[i].length > kLayerSteps || kBank[i].stepSize < -48 || kBank[i].stepSize > 48) return false;
  return true;
}
static_assert(bankFitsLayers(), "every bank pattern must fit a LayerBody (at most 16 steps, a step size an int8 holds)");
inline constexpr std::array<LayerBody, kBankCount> kBankBodies = makeBankBodies();

// ---- a corner's slot (design 3, 4.7, build note 8): up to 16 layers, each a bank id or an inline pattern, with its share in millionths ----
struct StoredLayer {
  std::int8_t bank = -1;       // a bank index (the layer IS that bank pattern), or -1: the inline `body`
  std::int32_t share = 0;      // millionths; a corner's shares sum to exactly kShareOne
  LayerBody body;              // inline layers only (a bank layer reads kBankBodies)
};
struct StoredCorner {
  std::uint8_t n = 0;
  StoredLayer layer[kMaxCornerLayers];
};
struct CornerSet {   // what ONE triple buffer carries: all four corners at once, so a write is atomic across them
  StoredCorner corner[kMaxCorners];
};

// The public input of one layer. `pattern` below `User` names a bank pattern; `User` takes the inline `user` pattern (validated and clamped like setUserPattern).
struct CornerLayer {
  Pattern pattern = Pattern::User;
  UserPattern user{};
  std::int32_t share = kShareOne;
};

// Shares in millionths from products: out[i] = prod[i] * 1e6 / total, floored; the units left over go to the largest remainders, ties to the earlier index,
// so the sum is EXACTLY kShareOne and rounding happens once. Needs 0 < prod[i] (or 0) and total = the sum of prod; n <= kMaxBlendLayers.
// prod * 1e6 stays below 2^63: a product is at most 1e6 (weight) * 1e6 (share) = 1e12, a weight-1e6 set's total at most 4e12.
inline void roundShares(const std::int64_t* prod, int n, std::int64_t total, std::int32_t* out) {
  std::int64_t rem[kMaxBlendLayers];
  std::int64_t sum = 0;
  for (int i = 0; i < n; ++i) {
    const std::int64_t num = prod[i] * kShareOne;
    out[i] = static_cast<std::int32_t>(num / total);
    rem[i] = num % total;
    sum += out[i];
  }
  for (std::int64_t left = kShareOne - sum; left > 0; --left) {   // left < n: there is always a layer not yet awarded
    int best = -1;
    for (int i = 0; i < n; ++i)
      if (rem[i] >= 0 && (best < 0 || rem[i] > rem[best])) best = i;
    ++out[best];
    rem[best] = -1;
  }
}

// One layer resolved for the audio thread: a view into a bank body or into the reader's slot (valid until the slot is handed back, which marks the
// resolved set dirty first), with the share after the operator.
struct RLayer {
  const PackedStep* steps = nullptr;
  const std::uint32_t* keys = nullptr;
  std::int32_t len = 1, stepSize = 12;
  StepUnit unit = StepUnit::Semitones;
  std::uint8_t plays = 0;
  std::uint32_t fold = 0;
  std::int32_t share = 0;
  std::int32_t origin = 0;   // the entry's corner (4 + the bank id for a bank entry): only the plant that keys the race by corner reads it
};

}  // namespace arp

#endif  // ARP_BLEND
