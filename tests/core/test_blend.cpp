// test_blend.cpp - the flag-on suite of the stochastic pattern blend (docs/design/morph-blend.md, ROADMAP T-007 CPU step; D-055, D-056).
// Built only under ARP_BLEND (tools/core_test.sh blend). Same charter as the other suites: each detector is preceded by its must-fail plant (an ARP_PLANT
// switch that makes the core wrong in exactly the way the detector must catch), and a plant that does not fire is itself a FAIL.
//
//   B1  a single-entry set (weight 1,000,000) is byte-identical to today's path, for every bank pattern and for `user` (the stream hash, counters apart)
//   B2  saved equals live: corners at awkward weights vs ONE corner holding the same layers with the same shares, through the real state machine
//   B3  weight 0 never wins (an entry at 0, and a layer whose share rounds to 0)
//   B4  chance at the extremes: 1,000 against 999,000, and 50/50, counted over a long seeded run against the table's own exact odds
//   B5  the tie hold: armed (a drawn alternative cannot break a promise), and cleared at each place the design lists
//   B6  repeats never shrink within a gesture as the set changes
//   B7  N1 (one terminal per note) and G1 (blocks of 1 / 7 / 64 / 512 / 4096 give one stream) under a blend with changing sets and corner writes
//   B8  A1: no allocation inside process() while sets change
//   B9  the operator (design 4.1): identical layers merge, layers sit in canonical order, shares round once by largest remainder and sum to exactly 1,000,000
//   B10 the tie hold's arming and its tail gate, and the epoch in the draw (design 4.4, 4.2)
// NOT covered here (listed in traces/2026-11-05-blend-cpu-flag.md): lane isolation, a save of a save, section 4.3's weak form, G4 and D1 under a blend.
// None of these sessions enters the committed stream digest (the digest log is switched off for the suite): they did not exist when it was cut, and the
// harness fingerprint does not know the set.
//
// 8 kHz and 120 bpm unless a check says otherwise: 1 beat = 4000 samples, a 1/16 step = 1000 samples = 3840 ticks.
#include "test_blend.h"

#if ARP_BLEND

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "arp/blend.h"
#include "harness.h"

namespace arp_test {
namespace {

PatternStep S(bool on = true, bool tie = false, int vel = 100, int gate = 100, int step = 0, int prob = 100, int ratchet = 1, int trig = 0, int pick = 0) {
  PatternStep p;
  p.on = on; p.tie = tie; p.vel = vel; p.gate = gate; p.step = step; p.prob = prob; p.ratchet = ratchet; p.trig = trig; p.pick = pick;
  return p;
}
UserPattern U(std::vector<PatternStep> steps, int stepSize = 12, StepUnit unit = StepUnit::Semitones) {
  UserPattern u;
  u.length = static_cast<int>(steps.size());
  u.stepSize = stepSize;
  u.stepUnit = unit;
  for (std::size_t i = 0; i < steps.size() && i < 16; ++i) u.steps[i] = steps[i];
  return u;
}
CornerLayer CL(const UserPattern& u, int share) { CornerLayer l; l.pattern = Pattern::User; l.user = u; l.share = share; return l; }
CornerLayer CB(Pattern p, int share) { CornerLayer l; l.pattern = p; l.share = share; return l; }
SetEntry E(Pattern p, int corner, int weight) { SetEntry e; e.pattern = p; e.corner = corner; e.weight = weight; return e; }
void setSet(Settings& st, std::initializer_list<SetEntry> es) {
  st.setN = static_cast<std::int32_t>(es.size());
  int i = 0;
  for (const SetEntry& e : es) st.set[i++] = e;
}
std::function<void(Core&)> corner(int c, std::vector<CornerLayer> layers) { return [c, layers](Core& core) { core.setCornerPattern(c, layers); }; }
Change C(int at, std::function<void(Settings&)> f) { return Change{at, std::move(f)}; }

// Layers with ties, prob below 100, ratchets, a long gate, a pitch offset (semitones and degrees), a trigger and different lengths (4, 3, 4), so each keeps its own position.
const UserPattern kL1 = U({S(), S(true, false, 100, 100, 0, 60, 2), S(true, false, 100, 150), S(true, true)});
const UserPattern kL2 = U({S(true, false, 80), S(true, true), S(true, false, 100, 100, 1, 100, 1, 3)});
const UserPattern kL3 = U({S(false), S(true, false, 120, 100, -1), S(true, true), S(true, false, 70, 100, 0, 100, 3)}, 7, StepUnit::Degrees);

bool anyNoteAt(const Run& r, std::int64_t sample) {
  for (const Rec& e : r.evs) if (e.t == EventType::NoteOn && e.a == sample) return true;
  return false;
}
int notesOf(const Run& r) { return static_cast<int>(onsOf(r).size()); }

// ====================================================================== B1: a single-entry set is today's path
Session singleBase(const Plant& pl, int variant) {
  Session s;
  s.sr = 8000; s.total = 24000; s.plants = pl;
  s.base.rate = Rate::R1_16; s.base.gate = 60; s.base.seed = 777; s.base.steps = 1;
  if (variant == 1) { s.base.order = Order::Random; s.base.repeats = 2; s.base.velRandom = 30; s.base.gateRandom = 20; s.base.swing = 600; }
  s.ins = {K(0, "a", 60), K(0, "b", 64), K(0, "c", 67), O(20000, "b")};
  return s;
}
// The corners of the `user` half: four DIFFERENT patterns, so a set that names the wrong corner plays the wrong notes.
const UserPattern& cornerPat(int c) {
  static const UserPattern v[4] = {kL1, kL2, kL3, U({S(true, false, 90, 80, 2), S(false), S(true, false, 110, 100, 0, 100, 2, 5)})};
  return v[c];
}
// How many of the single-entry comparisons differ from today's path (and how many were made).
int singleMismatches(const Plant& pl, int* made, int* eventsMin) {
  int bad = 0;
  *made = 0;
  *eventsMin = 1 << 30;
  auto compare = [&](const Session& ref, const Session& got) {
    const Run a = runOnce(ref, 512), b = runOnce(got, 512);
    ++*made;
    *eventsMin = std::min(*eventsMin, static_cast<int>(a.nEvents));
    bad += a.digestStream != b.digestStream || a.nEvents != b.nEvents;
  };
  for (int variant = 0; variant < 2; ++variant) {
    for (int p = 0; p < kBankCount; ++p) {
      Session ref = singleBase(pl, variant), got = singleBase(pl, variant);
      ref.base.pattern = static_cast<Pattern>(p);
      got.base.pattern = static_cast<Pattern>((p + 3) % kBankCount);   // the set must win over `pattern`
      setSet(got.base, {E(static_cast<Pattern>(p), 0, kShareOne)});
      compare(ref, got);
    }
    for (int c = 0; c < kMaxCorners; ++c) {
      Session ref = singleBase(pl, variant), got = singleBase(pl, variant);
      ref.base.pattern = Pattern::User;
      ref.userPattern = cornerPat(c);   // setUserPattern: all four corners the same, the plain user pattern of today
      got.base.pattern = Pattern::None;
      for (int i = 0; i < kMaxCorners; ++i) got.coreEdits.push_back({0, corner(i, {CL(cornerPat(i), kShareOne)})});
      setSet(got.base, {E(Pattern::User, c, kShareOne)});
      compare(ref, got);
    }
  }
  return bad;
}
void testSingleEntry() {
  std::puts("B1: a single-entry set (weight 1,000,000) is byte-identical to today's path");
  int made = 0, evMin = 0, mP = 0, eP = 0;
  const int bad1 = singleMismatches({"blendSetOffByOne"}, &mP, &eP);
  plant(bad1 > 0, "B1 catches a set entry that reads the wrong bank pattern: " + std::to_string(bad1) + " of " + std::to_string(mP) + " comparisons differ");
  const int bad2 = singleMismatches({"blendCornerIgnored"}, &mP, &eP);
  plant(bad2 > 0, "B1 catches a set entry that ignores its corner: " + std::to_string(bad2) + " of " + std::to_string(mP) + " comparisons differ");
  const int bad = singleMismatches({}, &made, &evMin);
  check(bad == 0 && made == 30, "B1: " + std::to_string(made) + " single-entry sets (11 bank patterns and 4 corners, in two sessions each: order up with transposition passes, and random order with repeats, note randomness and swing) hash identically to `pattern` / the plain user pattern; the quietest still emits " + std::to_string(evMin) + " events");
}

// ====================================================================== B2: saved equals live
// LIVE: each pattern in its own corner, the set weighting the corners. SAVED: ONE corner holding the same layers with the same shares, the set naming
// that corner at 1,000,000. Same input, same seed, ties, prob below 100, ratchets and repeats on: the streams must be identical.
Session liveSavedSession(const Plant& pl, const std::vector<UserPattern>& pats, const std::vector<int>& w, bool saved) {
  Session s;
  s.sr = 8000; s.total = 60000; s.plants = pl;
  s.base.rate = Rate::R1_16; s.base.gate = 70; s.base.seed = 4242; s.base.repeats = 5;
  s.ins = {K(0, "a", 60), K(0, "b", 64), K(0, "c", 67)};
  if (saved) {
    std::vector<CornerLayer> layers;
    for (std::size_t i = 0; i < pats.size(); ++i) layers.push_back(CL(pats[i], w[i]));
    s.coreEdits.push_back({0, corner(3, layers)});
    setSet(s.base, {E(Pattern::User, 3, kShareOne)});
  } else {
    for (std::size_t i = 0; i < pats.size(); ++i) s.coreEdits.push_back({0, corner(static_cast<int>(i), {CL(pats[i], kShareOne)})});
    s.base.setN = static_cast<std::int32_t>(pats.size());
    for (std::size_t i = 0; i < pats.size(); ++i) s.base.set[i] = E(Pattern::User, static_cast<int>(i), w[i]);
  }
  return s;
}
struct LiveCase { std::vector<UserPattern> pats; std::vector<int> w; const char* name; };
const std::vector<LiveCase>& liveCases() {
  static const std::vector<LiveCase> v = {
      {{kL1, kL2}, {333334, 666666}, "L1 / L2 at 333,334 / 666,666"},
      {{kL1, kL2}, {500000, 500000}, "L1 / L2 at 500,000 / 500,000"},
      {{kL2, kL3}, {100000, 900000}, "L2 / L3 at 100,000 / 900,000"},
      {{kL1, kL2, kL3}, {250000, 250001, 499999}, "L1 / L2 / L3 at 250,000 / 250,001 / 499,999"},
  };
  return v;
}
int liveSavedMismatches(const Plant& pl, int* distinctVels, int* events) {
  int bad = 0;
  *distinctVels = 1 << 30;
  *events = 1 << 30;
  for (const LiveCase& lc : liveCases()) {
    const Run live = runOnce(liveSavedSession(pl, lc.pats, lc.w, false), 64), saved = runOnce(liveSavedSession(pl, lc.pats, lc.w, true), 64);   // one block size: the stream hash interleaves events and step records per block
    bad += live.digestStream != saved.digestStream;
    if (pl.empty() && live.digestStream != saved.digestStream) std::printf("  note: %s: live %llu events, saved %llu\n", lc.name, static_cast<unsigned long long>(live.nEvents), static_cast<unsigned long long>(saved.nEvents));
    std::vector<int> vels;
    for (const Rec& e : onsOf(live)) if (std::find(vels.begin(), vels.end(), e.vel) == vels.end()) vels.push_back(e.vel);
    *distinctVels = std::min(*distinctVels, static_cast<int>(vels.size()));
    *events = std::min(*events, static_cast<int>(live.nEvents));
  }
  return bad;
}
void testSavedEqualsLive() {
  std::puts("B2: saved equals live (design 4.1, 4.2): a set of corners and the one corner holding the same layers play the same stream");
  int dv = 0, ev = 0;
  const int badP = liveSavedMismatches({"blendKeyByCorner"}, &dv, &ev);
  plant(badP > 0, "B2 catches a race keyed by corner instead of content: " + std::to_string(badP) + " of " + std::to_string(liveCases().size()) + " cases differ");
  const int bad = liveSavedMismatches({}, &dv, &ev);
  check(bad == 0, "B2: " + std::to_string(liveCases().size()) + " cases, every corner a SINGLE plain layer and the weights summing exactly (so only a corner-identity fault can show), through the real state machine with ties, prob < 100, ratchets and repeats = 5: identical stream hashes (events and step records)");
  check(dv >= 2 && ev >= 60, "B2: the cases really blend (at least " + std::to_string(dv) + " distinct velocities and " + std::to_string(ev) + " events in the quietest), so equality is not an empty stream's");
}

// MULTI-layer corners that SHARE a layer, at non-terminating weights (333,334 / 666,666): corner 0 = A 60 % + B 40 %, corner 1 = A 25 % + C 75 %. The saved corner holds
// A, B and C at the shares the operator's own rounding gives (roundShares on the exact products), listed in a DIFFERENT order. A is the layer with the highest fold,
// so the stacking order A B A C is never the canonical one.
struct Roles { UserPattern A, B, C; };
Roles sharedRoles() {
  std::array<UserPattern, 3> v = {kL1, kL2, kL3};
  const auto fold = [](const UserPattern& u) { return makeBody(u.length, u.stepSize, u.stepUnit, u.steps).fold; };
  std::sort(v.begin(), v.end(), [&](const UserPattern& a, const UserPattern& b) { return fold(a) > fold(b); });
  return {v[0], v[1], v[2]};
}
constexpr int kW0 = 333334, kW1 = 666666;
void sharedShares(std::int32_t out[3]) {   // A, B, C
  const std::int64_t prod[3] = {static_cast<std::int64_t>(kW0) * 600000 + static_cast<std::int64_t>(kW1) * 250000, static_cast<std::int64_t>(kW0) * 400000, static_cast<std::int64_t>(kW1) * 750000};
  roundShares(prod, 3, prod[0] + prod[1] + prod[2], out);
}
Session sharedSession(const Plant& pl, bool saved) {
  const Roles r = sharedRoles();
  Session s;
  s.sr = 8000; s.total = 60000; s.plants = pl;
  s.base.rate = Rate::R1_16; s.base.gate = 70; s.base.seed = 4242; s.base.repeats = 5;
  s.ins = {K(0, "a", 60), K(0, "b", 64), K(0, "c", 67)};
  if (saved) {
    std::int32_t sh[3];
    sharedShares(sh);
    s.coreEdits.push_back({0, corner(3, {CL(r.C, sh[2]), CL(r.A, sh[0]), CL(r.B, sh[1])})});
    setSet(s.base, {E(Pattern::User, 3, kShareOne)});
  } else {
    s.coreEdits.push_back({0, corner(0, {CL(r.A, 600000), CL(r.B, 400000)})});
    s.coreEdits.push_back({0, corner(1, {CL(r.A, 250000), CL(r.C, 750000)})});
    setSet(s.base, {E(Pattern::User, 0, kW0), E(Pattern::User, 1, kW1)});
  }
  return s;
}
void testSharedLayers() {
  std::puts("B2b: saved equals live with multi-layer corners that share a layer");
  const Run pl = runOnce(sharedSession({"blendKeyByCorner"}, false), 64), ps = runOnce(sharedSession({"blendKeyByCorner"}, true), 64);
  plant(pl.digestStream != ps.digestStream, "B2b catches a race keyed by corner when the corners are multi-layer and share a layer");
  const Run live = runOnce(sharedSession({}, false), 64), saved = runOnce(sharedSession({}, true), 64);
  check(live.digestStream == saved.digestStream && live.nEvents > 60, "B2b: two 2-layer corners sharing layer A at 333,334 / 666,666, against ONE corner of A, B, C at the operator's rounded shares in another order: identical stream hashes (" + std::to_string(live.nEvents) + " events). The stream is blind to a 1 ppm rounding fault: B9 checks the shares themselves");
}

// ====================================================================== B9: the operator, as its resolved layers
// Read from the core (blendLayerShares) after the first evaluated step. The same sets as B2b: the layers of the two corners are A B A C, the products non-terminating, and the
// canonical order is ascending fold, so the answer is C, B, A with shares 499,999 / 133,334 / 366,667 (known answers: floors give 499,999 / 133,333 / 366,666 and leave 2 over,
// which go to the largest remainders .9 (A) and .6 (B); C's .5 stays).
struct OpOut { int n = 0; std::int32_t sh[8] = {}; };
OpOut opShares(Session s) {
  OpOut o;
  s.total = 3000;
  s.probe = [&o](int, int, const Core& c) { o.n = c.blendLayerShares(o.sh, 8); };
  runOnce(s, 64);
  return o;
}
void testOperator() {
  std::puts("B9: the operator (design 4.1)");
  const auto good = [](const OpOut& o) { return o.n == 3 && o.sh[0] == 499999 && o.sh[1] == 133334 && o.sh[2] == 366667; };
  const auto show = [](const OpOut& o) { std::string t = std::to_string(o.n) + " layers:"; for (int i = 0; i < o.n && i < 8; ++i) t += " " + std::to_string(o.sh[i]); return t; };
  for (const char* name : {"blendNoMerge", "blendNoSort", "blendFloorShares"}) {
    const OpOut o = opShares(sharedSession({name}, false));
    plant(!good(o), std::string("B9 catches ") + name + ": " + show(o));
  }
  const OpOut live = opShares(sharedSession({}, false));
  check(good(live), "B9: A B A C merge to three layers in canonical order, rounded once by largest remainder: " + show(live));
  // identical layers: two corners holding the SAME pattern, 50 / 50, are one layer (no draw, byte-identical to the one entry)
  const auto twin = [](const Plant& pl, bool two) {
    Session s;
    s.sr = 8000; s.total = 3000; s.plants = pl;
    s.base.rate = Rate::R1_16; s.base.seed = 7;
    s.ins = {K(0, "a", 60)};
    s.coreEdits.push_back({0, corner(0, {CL(kL1, kShareOne)})});
    s.coreEdits.push_back({0, corner(1, {CL(kL1, kShareOne)})});
    if (two) setSet(s.base, {E(Pattern::User, 0, 500000), E(Pattern::User, 1, 500000)});
    else setSet(s.base, {E(Pattern::User, 0, kShareOne)});
    return s;
  };
  const OpOut tp = opShares(twin({"blendNoMerge"}, true)), t2 = opShares(twin({}, true)), t1 = opShares(twin({}, false));
  plant(tp.n == 2, "B9 catches identical layers never merged: " + show(tp));
  check(t2.n == 1 && t2.sh[0] == kShareOne && t1.n == 1 && runOnce(twin({}, true), 64).digestStream == runOnce(twin({}, false), 64).digestStream,
        "B9: two corners holding the same pattern at 50 / 50 are ONE layer (" + show(t2) + "), and play exactly what the one entry plays");
}

// ====================================================================== B10b: the epoch in the draw (design 4.2: lane 5 draws on the epoch like every lane)
// Transport stopped: the free clock restarts at every gesture and its epoch goes up, so the same step numbers draw differently the second time. Two gestures, 20 steps each, two
// layers differing only in velocity: the velocities must differ between the gestures (they would be identical were the epoch left out of the draw).
void testEpoch() {
  std::puts("B10: the epoch reaches the race");
  const auto gestures = [](const Plant& pl) {
    Session s;
    s.sr = 8000; s.total = 52000; s.plants = pl;
    s.host = std::make_shared<SimHost>(8000, 120, 0, false);
    s.base.rate = Rate::R1_16; s.base.gate = 50; s.base.seed = 11;
    s.coreEdits.push_back({0, corner(0, {CL(U({S(true, false, 100)}), kShareOne)})});
    s.coreEdits.push_back({0, corner(1, {CL(U({S(true, false, 50)}), kShareOne)})});
    setSet(s.base, {E(Pattern::User, 0, 500000), E(Pattern::User, 1, 500000)});
    s.ins = {K(0, "a", 60), O(19500, "a"), K(30000, "b", 60), O(49500, "b")};
    const Run r = runOnce(s, 64);
    std::vector<int> g1, g2;
    for (const Rec& e : onsOf(r)) (e.a < 25000 ? g1 : g2).push_back(e.vel);
    return std::make_pair(g1, g2);
  };
  const auto mut = gestures({"drawIgnoresEpoch"}), clean = gestures({});
  plant(mut.first.size() >= 15 && mut.first == mut.second, "B10 catches a race that leaves the epoch out: both gestures draw the same " + std::to_string(mut.first.size()) + " velocities");
  check(clean.first.size() >= 15 && clean.second.size() >= 15 && clean.first != clean.second, "B10: the second free-clock gesture (epoch 2) draws differently from the first (epoch 1) over " + std::to_string(clean.first.size()) + " steps each");
}

// ====================================================================== B3: weight 0 never wins
// A and B(marker: a trigger on lane 7, a pitch offset) in two corners. {A at 1e6, B at 0} must play exactly what {A at 1e6} plays. Second: a corner of two
// layers (A' at 999,999 and the marker at 1) at weight 1, beside C at 999,999: the marker's final share rounds to 0, so it must play exactly what the
// corner holding A' alone plays.
Session zeroSession(const Plant& pl, int which) {
  Session s;
  s.sr = 8000; s.total = 30000; s.plants = pl;
  s.base.rate = Rate::R1_16; s.base.gate = 70; s.base.seed = 31337;
  s.ins = {K(0, "a", 60), K(0, "b", 64)};
  const UserPattern marker = U({S(true, false, 100, 100, 3, 100, 1, 7)});
  s.coreEdits.push_back({0, corner(0, {CL(kL1, kShareOne)})});
  s.coreEdits.push_back({0, corner(1, {CL(marker, kShareOne)})});
  switch (which) {
    case 0: setSet(s.base, {E(Pattern::User, 0, kShareOne), E(Pattern::User, 1, 0)}); break;                 // an entry at weight 0
    case 1: setSet(s.base, {E(Pattern::User, 1, 0), E(Pattern::User, 0, kShareOne)}); break;                 // ... listed first
    case 2: setSet(s.base, {E(Pattern::User, 0, kShareOne)}); break;                                          // the reference of both
    case 3:   // a layer whose share rounds to 0
      s.coreEdits.push_back({0, corner(2, {CL(kL1, 999999), CL(marker, 1)})});
      s.coreEdits.push_back({0, corner(3, {CL(kL2, kShareOne)})});
      setSet(s.base, {E(Pattern::User, 2, 1), E(Pattern::User, 3, 999999)});
      break;
    default:  // 4: the reference of 3: the corner holds the first layer alone
      s.coreEdits.push_back({0, corner(2, {CL(kL1, kShareOne)})});
      s.coreEdits.push_back({0, corner(3, {CL(kL2, kShareOne)})});
      setSet(s.base, {E(Pattern::User, 2, 1), E(Pattern::User, 3, 999999)});
  }
  return s;
}
int markerHits(const Run& r) {
  int n = 0;
  for (const Rec& e : r.evs) n += (e.t == EventType::Trigger && e.lane == 7);
  return n;
}
struct ZeroResult { int bad = 0; int markers = 0; int events = 0; };
ZeroResult zeroCheck(const Plant& pl) {
  ZeroResult z;
  const Run ref = runOnce(zeroSession(pl, 2), 64), ref2 = runOnce(zeroSession(pl, 4), 64);
  for (int which : {0, 1}) {
    const Run r = runOnce(zeroSession(pl, which), 64);
    z.bad += r.digestStream != ref.digestStream;
    z.markers += markerHits(r);
  }
  const Run r3 = runOnce(zeroSession(pl, 3), 64);
  z.bad += r3.digestStream != ref2.digestStream;
  z.markers += markerHits(r3);
  z.events = static_cast<int>(std::min(ref.nEvents, ref2.nEvents));
  return z;
}
void testZeroWeight() {
  std::puts("B3: weight 0 never wins (design 4.2)");
  const ZeroResult p = zeroCheck({"blendZeroWeightCounts"});
  plant(p.bad > 0 && p.markers > 0, "B3 catches a weight of 0 read as a full weight: " + std::to_string(p.bad) + " of 3 streams differ and the marker fires " + std::to_string(p.markers) + " times");
  const ZeroResult z = zeroCheck({});
  check(z.bad == 0 && z.markers == 0, "B3: an entry at weight 0 (listed second or first) and a layer whose share rounds to 0 (999,999 / 1 at weight 1 beside 999,999) play exactly what their references play, and the lane-7 marker never fires");
  check(z.events > 40, "B3: the references are not empty streams (" + std::to_string(z.events) + " events in the quieter)");
}

// ====================================================================== B4: chance at the extremes
// Two one-step patterns that differ only in velocity (100 and 50), one held key, 1/64 notes: each step offers both and the velocity says which won.
// The EXACT odds come from the table itself (all 4096 x 4096 pairs of bins, the same tie rule), so the count has a stated tolerance of five sigma around
// them, not around w / (wA + wB), which the table quantises (the exact odds at 1,000 / 999,000 are 0.000997, not 0.001: 0.26 % off). The run is seeded, so the count is exact: it is pinned too.
double raceOdds(std::uint32_t keyA, std::uint32_t keyB, std::uint64_t wA, std::uint64_t wB) {   // P(A wins)
  std::uint64_t wins = 0;
  for (int i = 0; i < 4096; ++i)
    for (int j = 0; j < 4096; ++j) {
      const std::uint64_t lhs = static_cast<std::uint64_t>(kBlendE[i]) * wB, rhs = static_cast<std::uint64_t>(kBlendE[j]) * wA;   // A better: E_A / wA < E_B / wB
      wins += lhs < rhs || (lhs == rhs && keyA < keyB);
    }
  return static_cast<double>(wins) / (4096.0 * 4096.0);
}
Session chanceSession(const Plant& pl, int wA, int wB, int steps) {
  Session s;
  s.sr = 8000; s.total = steps * 250 + 1000; s.maxBlock = 4096; s.plants = pl;
  s.base.rate = Rate::R1_64; s.base.gate = 80; s.base.seed = 2026;
  s.ins = {K(0, "a", 60)};
  s.coreEdits.push_back({0, corner(0, {CL(U({S(true, false, 100)}), kShareOne)})});
  s.coreEdits.push_back({0, corner(1, {CL(U({S(true, false, 50)}), kShareOne)})});
  setSet(s.base, {E(Pattern::User, 0, wA), E(Pattern::User, 1, wB)});
  return s;
}
struct ChanceCase { int wA, wB; long pinnedA; };
// pinnedA: the number of velocity-100 notes (A) among the 40,004 notes of the seeded run, taken from the first run of this core and pinned (a change to the draw, the table or the race moves it).
constexpr int kChanceSteps = 40000;
const std::vector<ChanceCase>& chanceCases() {
  static const std::vector<ChanceCase> v = {{1000, 999000, 38}, {500000, 500000, 19884}, {999000, 1000, 39972}};
  return v;
}
struct ChanceResult { bool inTol = true, pinned = true; std::string text; };
ChanceResult chanceCheck(const Plant& pl) {
  ChanceResult out;
  const UserPattern pa = U({S(true, false, 100)}), pb = U({S(true, false, 50)});
  const std::uint32_t ka = canonKey(canonOf(pack(pa.steps[0]), 12, StepUnit::Semitones)), kb = canonKey(canonOf(pack(pb.steps[0]), 12, StepUnit::Semitones));
  for (const ChanceCase& cc : chanceCases()) {
    const Run r = runOnce(chanceSession(pl, cc.wA, cc.wB, kChanceSteps), 4096);
    long a = 0, n = 0;
    for (const Rec& e : onsOf(r)) { ++n; a += e.vel == 100; }
    const double p = raceOdds(ka, kb, static_cast<std::uint64_t>(cc.wA), static_cast<std::uint64_t>(cc.wB));
    const double want = static_cast<double>(n) * p, tol = 5.0 * std::sqrt(static_cast<double>(n) * p * (1 - p)) + 1;
    const bool ok = std::fabs(static_cast<double>(a) - want) <= tol;
    out.inTol = out.inTol && ok && n > kChanceSteps - 50;
    out.pinned = out.pinned && (cc.pinnedA < 0 || a == cc.pinnedA);
    char buf[200];
    std::snprintf(buf, sizeof buf, " [%d/%d: %ld of %ld notes are A, the table's odds say %.1f +- %.1f, pinned %ld]", cc.wA, cc.wB, a, n, want, tol, cc.pinnedA);
    out.text += buf;
  }
  return out;
}
void testChance() {
  std::puts("B4: chance at the extremes (design 4.2, 5)");
  const ChanceResult p = chanceCheck({"blendInvertWeight"});
  plant(!p.inTol && !p.pinned, "B4 catches a race that takes E * weight instead of E / weight:" + p.text);
  const ChanceResult c = chanceCheck({});
  check(c.inTol, "B4: over " + std::to_string(kChanceSteps) + " seeded steps each case is within five sigma of the table's own exact odds:" + c.text);
  check(c.pinned, "B4: the counts equal their pinned values (the run is deterministic)");
}

// ====================================================================== B5: the tie hold
// P = [on, tie], Q = [on, on at velocity 50]: at an even step both offer the same note (one alternative, no draw); at an odd one P offers a tie and Q a note.
// P-heavy, so the step-1 look-ahead from step 0 usually draws P's tie: the note extends over step 1 and arms a hold to step 1 (design 4.4).
const UserPattern kHoldP = U({S(), S(true, true)});
const UserPattern kHoldQ = U({S(), S(true, false, 50)});
constexpr std::int64_t kNoHold = kNoTick;
Session holdSession(const Plant& pl, std::uint32_t seed, int total, const UserPattern& P = kHoldP, const UserPattern& Q = kHoldQ, int wP = 900000) {
  Session s;
  s.sr = 8000; s.total = total; s.plants = pl;
  s.base.rate = Rate::R1_16; s.base.gate = 80; s.base.seed = seed;
  setSet(s.base, {E(Pattern::User, 0, wP), E(Pattern::User, 1, kShareOne - wP)});   // S1: P-heavy
  s.coreEdits.push_back({0, corner(0, {CL(P, kShareOne)})});
  s.coreEdits.push_back({0, corner(1, {CL(Q, kShareOne)})});
  s.ins = {K(0, "a", 60)};
  return s;
}
// the set the puck moves to: Q-heavy, so the same step-1 draw now offers Q's note
void toQHeavy(Settings& st) { setSet(st, {E(Pattern::User, 0, 1), E(Pattern::User, 1, 999999)}); }
std::vector<std::int64_t> holdTrace(Session s, Run* out = nullptr) {   // blendHoldUntil() after EVERY sample (blocks of 1)
  std::vector<std::int64_t> t;
  s.probe = [&t](int, int, const Core& c) { t.push_back(c.blendHoldUntil()); };
  Run r = runOnce(s, 1);
  if (out) *out = std::move(r);
  return t;
}
std::int64_t at(const std::vector<std::int64_t>& t, std::size_t i) { return i < t.size() ? t[i] : -2; }

struct HoldEvent {
  const char* name;
  const char* plantName;
  int before, observe;   // the sample just before the event takes effect, and the sample after which the hold must read cleared
  std::function<void(Session&)> apply;
  const char* alsoOff = nullptr;   // a second clear site left out of BOTH runs, because it would clear the hold anyway (below)
};
const std::vector<HoldEvent>& holdEvents() {
  static const std::vector<HoldEvent> v = {
      {"a key-adding press (a revive)", "holdKeepsRevive", 499, 500, [](Session& s) { s.ins.push_back(K(500, "b", 64)); }},
      {"a gesture start (all keys let go, then a press)", "holdKeepsRevive", 499, 500, [](Session& s) { s.ins.push_back(O(400, "a")); s.ins.push_back(K(500, "c", 60)); }},
      {"a transport jump (an edge re-anchors)", "holdKeepsReanchor", 499, 500, [](Session& s) {
         auto host = std::make_shared<SimHost>(s.sr, s.bpm);
         host->set(500, std::nullopt, 10.01);   // a seek between grid steps: the next step is a whole 959 samples away
         s.host = host;
       }},
      {"a rate switch", "holdKeepsRateSwitch", 999, 1000, [](Session& s) { s.cfg.push_back(C(500, [](Settings& st) { st.rate = Rate::R1_8; })); }},
      {"adopting a changed restart", "holdKeepsRestartAdopt", 999, 1000, [](Session& s) { s.cfg.push_back(C(500, [](Settings& st) { st.restart = Restart::Free; })); }},
      {"the arp switching off", "holdKeepsArpOff", 499, 500, [](Session& s) { s.cfg.push_back(C(500, [](Settings& st) { st.arpEnabled = false; })); }},
      {"a Panic", "holdKeepsPanic", 499, 500, [](Session& s) { s.ins.push_back(Pan(500)); }},
      // reset() leaves the arp switched off, so the next process() switches it on again, and that re-anchors and clears the hold by itself: with the
      // re-anchor's clear left out of both runs, what clears it is reset() alone
      {"reset()", "holdKeepsReset", 499, 500, [](Session& s) { s.resets = {500}; }, "holdKeepsReanchor"},
  };
  return v;
}
// The bar anchor needs its own bar: 5/16, so bar 0 is steps 0..4 and a hold armed at step 4 reaches the first step of bar 1 (step 5).
Session barSession(const Plant& pl, std::uint32_t seed) {
  Session s = holdSession(pl, seed, 6500);
  s.base.restart = Restart::Bar;
  s.tweak = [](int, Transport& t) { t.timeSigNum = 5; t.timeSigDen = 16; };
  return s;
}
void testHold() {
  std::puts("B5: the tie hold (design 4.4)");
  // a seed where step 0's look-ahead draws P's tie (the hold arms), and the Q-heavy set that arrives at sample 500 would otherwise play Q's note on step 1
  std::uint32_t seed = 0;
  for (std::uint32_t sd = 1; sd < 400 && seed == 0; ++sd) {
    Session a = holdSession({}, sd, 1400), b = holdSession({"blendNoHold"}, sd, 1400);
    a.cfg.push_back(C(500, toQHeavy));
    b.cfg.push_back(C(500, toQHeavy));
    Run ra, rb;
    const auto ta = holdTrace(a, &ra);
    holdTrace(b, &rb);
    if (at(ta, 0) == 1 && !anyNoteAt(ra, 1000) && anyNoteAt(rb, 1000)) seed = sd;
  }
  check(seed != 0, "B5: a seed exists where step 0 arms the hold and the Q-heavy set would play a note on step 1 (seed " + std::to_string(seed) + ")");
  if (seed == 0) return;
  {
    Session a = holdSession({}, seed, 1400), b = holdSession({"blendNoHold"}, seed, 1400);
    a.cfg.push_back(C(500, toQHeavy));
    b.cfg.push_back(C(500, toQHeavy));
    Run ra, rb;
    const auto ta = holdTrace(a, &ra);
    const auto tb = holdTrace(b, &rb);
    plant(at(tb, 0) == kNoHold && anyNoteAt(rb, 1000), "B5 catches a hold that is never armed: the note's tail is broken by step 1's drawn note");
    check(at(ta, 0) == 1 && at(ta, 499) == 1 && !anyNoteAt(ra, 1000) && anyNoteAt(ra, 0),
          "B5: armed: step 0 plays and looks ahead over a drawn tie, so the hold lasts to step 1 (blendHoldUntil() = " + std::to_string(at(ta, 0)) + "), and the Q-heavy set arriving after it plays NO note on step 1");
  }
  for (const HoldEvent& ev : holdEvents()) {
    Plant pa, pb = {ev.plantName};
    if (ev.alsoOff) { pa.push_back(ev.alsoOff); pb.push_back(ev.alsoOff); }
    Session a = holdSession(pa, seed, 1400), b = holdSession(pb, seed, 1400);
    ev.apply(a);
    ev.apply(b);
    const auto ta = holdTrace(a), tb = holdTrace(b);
    const std::size_t pre = static_cast<std::size_t>(ev.before), obs = static_cast<std::size_t>(ev.observe);
    plant(at(ta, 0) == 1 && at(tb, 0) == 1 && at(tb, pre) == 1 && at(tb, obs) == 1, std::string("B5 catches a hold left armed by ") + ev.name + " (plant " + ev.plantName + ": it still reads " + std::to_string(at(tb, obs)) + ")");
    check(at(ta, 0) == 1 && at(ta, pre) == 1 && at(ta, obs) == kNoHold, std::string("B5: armed before (read ") + std::to_string(at(ta, pre)) + "), cleared by " + ev.name + " (read " + std::to_string(at(ta, obs)) + ")");
  }
  // the bar anchor: a hold armed on the last step of bar 0 must not suppress the first step of bar 1
  std::uint32_t bseed = 0;
  for (std::uint32_t sd = 1; sd < 400 && bseed == 0; ++sd) {
    Run rb;
    const auto tb = holdTrace(barSession({"holdKeepsBarAnchor"}, sd), &rb);
    if (at(tb, 4000) == 5 && !anyNoteAt(rb, 5000)) bseed = sd;
  }
  check(bseed != 0, "B5: a seed exists where the last step of a 5/16 bar arms a hold into the next bar's first step (seed " + std::to_string(bseed) + ")");
  if (bseed != 0) {
    Run ra, rb;
    const auto ta = holdTrace(barSession({}, bseed), &ra);
    const auto tb = holdTrace(barSession({"holdKeepsBarAnchor"}, bseed), &rb);
    plant(at(tb, 4000) == 5 && !anyNoteAt(rb, 5000) && at(tb, 5000) == 5, "B5 catches a hold left armed by the bar anchor: the new bar's first step is held silent (still " + std::to_string(at(tb, 5000)) + ")");
    check(at(ta, 4000) == 5 && anyNoteAt(ra, 5000) && at(ta, 5000) != 5, "B5: armed to step 5 on the last step of bar 0 (read " + std::to_string(at(ta, 4000)) + "), cleared by the bar anchor: bar 1's first step plays");
  }
  // an armed hold outlives the set collapsing to ONE layer: the note's promise was made by the blend (choice 5); Q alone would play step 1
  {
    Session a = holdSession({}, seed, 1400), b = holdSession({"blendHoldIgnoredOnSingle"}, seed, 1400);
    const auto toQAlone = [](Settings& st) { setSet(st, {E(Pattern::User, 1, kShareOne)}); };
    a.cfg.push_back(C(500, toQAlone));
    b.cfg.push_back(C(500, toQAlone));
    Run ra, rb;
    const auto ta = holdTrace(a, &ra);
    holdTrace(b, &rb);
    plant(at(ta, 0) == 1 && anyNoteAt(rb, 1000), "B5 catches a hold dropped when the set collapses to one layer: Q alone then plays step 1 over the note's tail");
    check(at(ta, 0) == 1 && !anyNoteAt(ra, 1000), "B5: the armed hold outlives the set collapsing to one layer: Q alone plays NO note on step 1");
  }
  // the hold is armed by "it or any counted step" (design 4.4): here the note's own step offers two alternatives (velocity 100 or 50) and the one tied step after it
  // offers one (a tie in both layers), so ONLY the note's own step can arm it
  {
    const UserPattern p = U({S(true, false, 100), S(true, true)}), q = U({S(true, false, 50), S(true, true)});
    const auto armedAt0 = [&](const Plant& pl) { return at(holdTrace(holdSession(pl, 1, 400, p, q, 500000)), 0); };
    const std::int64_t clean = armedAt0({}), mut = armedAt0({"blendHoldTiedOnly"});
    plant(mut == kNoHold, "B5 catches a hold armed only by the tied steps' alternatives, not the note's own step (it reads " + std::to_string(mut) + ")");
    check(clean == 1, "B5: the note's own step arms the hold when only it offered a choice (blendHoldUntil() = " + std::to_string(clean) + ")");
  }
  // the tail gate comes from the DRAWN step at kAbs + t: P's tied step has gate 50, Q's step 1 is a note, the note's own step has gate 100
  {
    const UserPattern p = U({S(true, false, 100, 100), S(true, true, 100, 50)});
    std::uint32_t tseed = 0;
    for (std::uint32_t sd = 1; sd < 400 && tseed == 0; ++sd)
      if (at(holdTrace(holdSession({}, sd, 1400, p, kHoldQ)), 0) == 1) tseed = sd;
    check(tseed != 0, "B5: a seed exists where step 0 looks ahead over P's tied step (seed " + std::to_string(tseed) + ")");
    if (tseed != 0) {
      const auto offAt = [&](const Plant& pl) {   // the sample of the first note's NoteOff
        Run r;
        holdTrace(holdSession(pl, tseed, 2500, p, kHoldQ), &r);   // past the plant's later off, or the final reset() would take it at the end
        for (const Rec& e : r.evs) if (e.t == EventType::NoteOff) return e.a;
        return std::int64_t{-1};
      };
      // the tail: on tick 3840 of step 1, gate 80 % of a 3840-tick step times the drawn step's gate 50 % = 1536 ticks, ending at tick 5376 = sample 1400 (with the note's own 100 %: 1800)
      const std::int64_t clean = offAt({}), mut = offAt({"blendTailGateOwn"});
      plant(mut != 1400, "B5 catches a tail gate read from the note's own step: the off lands at sample " + std::to_string(mut));
      check(clean == 1400, "B5: a tied note's tail uses the DRAWN tied step's gate: its off lands at sample " + std::to_string(clean));
    }
  }
}

// ====================================================================== B6: repeats never shrink within a gesture
// Q4: four steps, all on; R2 and R2': two steps, all on. Three held keys, order up: C = 12 for Q4, 6 for R2. Set 1 = Q4 + R2 (C = 12), then at step 8 set 2 =
// R2 + R2' (C = 6). repeats = 2: the mark keeps the threshold at 2 x 12 = 24 steps; without it the arp stops at 12. One pattern counts exactly as today.
Session repeatsSession(const Plant& pl, int which) {
  Session s;
  s.sr = 8000; s.total = 40000; s.plants = pl;
  s.base.rate = Rate::R1_16; s.base.gate = 60; s.base.seed = 5; s.base.repeats = 2;
  s.ins = {K(0, "a", 60), K(0, "b", 64), K(0, "c", 67)};
  const UserPattern q4 = U({S(true, false, 90), S(true, false, 95), S(true, false, 100), S(true, false, 105)});
  const UserPattern r2 = U({S(true, false, 110), S(true, false, 115)});
  const UserPattern r2b = U({S(true, false, 120), S(true, false, 125)});
  s.coreEdits.push_back({0, corner(0, {CL(q4, kShareOne)})});
  s.coreEdits.push_back({0, corner(1, {CL(r2, kShareOne)})});
  s.coreEdits.push_back({0, corner(2, {CL(r2b, kShareOne)})});
  if (which == 0) {
    setSet(s.base, {E(Pattern::User, 0, 500000), E(Pattern::User, 1, 500000)});
    s.cfg.push_back(C(7500, [](Settings& st) { setSet(st, {E(Pattern::User, 1, 500000), E(Pattern::User, 2, 500000)}); }));   // adopted at step 8
  } else if (which == 1) {
    setSet(s.base, {E(Pattern::User, 1, kShareOne)});   // R2 alone
  } else {   // 2: Q4 + R2 (C = 12), then ONE layer (R2, C = 6) at step 8; 3 and 4: Q4 + R2, then R2 + R2' at step 7, then the gesture ends (3) / the transport jumps (4) at 8500
    setSet(s.base, {E(Pattern::User, 0, 500000), E(Pattern::User, 1, 500000)});
    if (which == 2) {
      s.cfg.push_back(C(7500, [](Settings& st) { setSet(st, {E(Pattern::User, 1, kShareOne)}); }));
    } else {
      s.cfg.push_back(C(6500, [](Settings& st) { setSet(st, {E(Pattern::User, 1, 500000), E(Pattern::User, 2, 500000)}); }));
      if (which == 3) {
        s.ins.push_back(O(8500, "a")); s.ins.push_back(O(8500, "b")); s.ins.push_back(O(8500, "c"));
        s.ins.push_back(K(8600, "a2", 60)); s.ins.push_back(K(8600, "b2", 64)); s.ins.push_back(K(8600, "c2", 67));
      } else {
        auto host = std::make_shared<SimHost>(s.sr, s.bpm);
        host->set(8500, std::nullopt, 10.01);
        s.host = host;
      }
    }
  }
  return s;
}
int notesFrom(const Run& r, std::int64_t from) {
  int n = 0;
  for (const Rec& e : onsOf(r)) n += e.a >= from;
  return n;
}
void testRepeats() {
  std::puts("B6: repeats never shrink within a gesture as the set changes (design 4.6)");
  const int plantNotes = notesOf(runOnce(repeatsSession({"blendDropHighWater"}, 0), 64));
  plant(plantNotes != 24, "B6 catches a dropped high-water mark: the arp stops after " + std::to_string(plantNotes) + " notes instead of 24");
  const int notes = notesOf(runOnce(repeatsSession({}, 0), 64));
  check(notes == 24, "B6: Q4 + R2 (C = 12) then R2 + R2' (C = 6) at step 8, repeats = 2: " + std::to_string(notes) + " notes (the mark holds the threshold at 2 x 12 = 24)");
  const int single = notesOf(runOnce(repeatsSession({}, 1), 64));
  check(single == 12, "B6: one pattern counts exactly as today: R2 alone, repeats = 2, three keys: " + std::to_string(single) + " notes (2 x 6)");
  // D-054: "the count never shrinks until the next gesture": the mark outlives the blend collapsing to ONE layer
  const int collapsedPlant = notesOf(runOnce(repeatsSession({"blendHighWaterOnlyMulti"}, 2), 64));
  plant(collapsedPlant != 24, "B6 catches a mark tested only while two layers play: Q4 + R2 collapsing to R2 alone stops after " + std::to_string(collapsedPlant) + " notes instead of 24");
  const int collapsed = notesOf(runOnce(repeatsSession({}, 2), 64));
  check(collapsed == 24, "B6: Q4 + R2 (C = 12) collapsing to R2 alone (C = 6) at step 8, repeats = 2: " + std::to_string(collapsed) + " notes (the mark still holds 2 x 12 = 24)");
  // ... and it clears wherever the repeat count resets: a gesture start, a transport edge
  for (int which : {3, 4}) {
    const char* plantName = which == 3 ? "blendKeepsHighWaterAtRevive" : "blendKeepsHighWaterAtEdge";
    const char* what = which == 3 ? "a gesture start (all keys let go at 8500, pressed again at 8600)" : "a transport edge (a seek at 8500)";
    const int from = which == 3 ? 8600 : 8500;
    const int mut = notesFrom(runOnce(repeatsSession({plantName}, which), 64), from), clean = notesFrom(runOnce(repeatsSession({}, which), 64), from);
    plant(mut != 12, std::string("B6 catches a mark that survives ") + what + ": " + std::to_string(mut) + " notes after it instead of 12");
    check(clean == 12, std::string("B6: the mark clears at ") + what + ": R2 + R2' (C = 6) then play 2 x 6 = " + std::to_string(clean) + " notes");
  }
}

// ====================================================================== B7: N1 and G1 under a blend with changing sets
Session changingSession(const Plant& pl) {
  Session s;
  s.sr = 8000; s.total = 24000; s.maxBlock = 4096; s.plants = pl;
  s.base.rate = Rate::R1_32; s.base.gate = 120; s.base.seed = 99; s.base.steps = 1;
  s.coreEdits.push_back({0, corner(0, {CL(kL1, kShareOne)})});
  s.coreEdits.push_back({0, corner(1, {CL(kL2, kShareOne)})});
  s.coreEdits.push_back({0, corner(2, {CL(kL3, 600000), CB(Pattern::SparseChance, 400000)})});
  s.coreEdits.push_back({9000, corner(1, {CL(kL2, 500000), CL(kL1, 500000)})});   // a corner written mid-session, while a set that names it plays
  setSet(s.base, {E(Pattern::User, 0, 500000), E(Pattern::User, 1, 500000)});
  s.cfg.push_back(C(4100, [](Settings& st) { setSet(st, {E(Pattern::User, 0, 200000), E(Pattern::User, 1, 300000), E(Pattern::User, 2, 500000)}); }));
  s.cfg.push_back(C(8300, [](Settings& st) { setSet(st, {E(Pattern::TiedLegato, 0, 400000), E(Pattern::User, 2, 600000)}); }));
  s.cfg.push_back(C(12100, [](Settings& st) { setSet(st, {E(Pattern::Gallop, 0, 250000), E(Pattern::User, 1, 750000)}); }));
  s.cfg.push_back(C(17100, [](Settings& st) { st.setN = 0; st.pattern = Pattern::TiedLegato; }));
  s.cfg.push_back(C(20100, [](Settings& st) { setSet(st, {E(Pattern::User, 0, 700000), E(Pattern::User, 2, 300000)}); }));
  s.ins = {K(0, "a", 60), K(700, "b", 64), K(3300, "c", 67), O(10000, "b"), Pan(15000), K(15500, "a2", 62), K(15800, "b2", 65)};
  return s;
}
void testN1G1() {
  std::puts("B7: N1 and G1 under a blend with changing sets and corner writes");
  const std::array<int, 5> blocks = {1, 7, 64, 512, 4096};
  auto verdict = [&](const Plant& pl, int* events, bool* n1Clean) {
    std::string ref;
    bool same = true;
    *n1Clean = true;
    for (int b : blocks) {
      const Run r = runOnce(changingSession(pl), b);
      *n1Clean = *n1Clean && n1(r).empty();
      if (b == blocks[0]) { ref = streamOf(r); *events = static_cast<int>(r.evs.size()); }
      else {
        const std::string got = streamOf(r);
        if (pl.empty() && got != ref) {
          std::size_t i = 0;
          while (i < got.size() && i < ref.size() && got[i] == ref[i]) ++i;
          std::printf("  note: block %d differs from block 1 near: %s\n", b, ref.substr(i > 60 ? i - 60 : 0, 120).c_str());
        }
        same = same && got == ref;
      }
    }
    return same;
  };
  int ev = 0;
  bool n1ok = true;
  const bool gPlant = verdict({"blendDrawFromBlock"}, &ev, &n1ok);
  plant(!gPlant, "G1 catches a race drawn on the step's offset in its block instead of the grid");
  verdict({"dropRelease"}, &ev, &n1ok);
  plant(!n1ok, "N1 catches a release dropped under a blend");
  const bool g = verdict({}, &ev, &n1ok);
  check(g && ev > 60, "G1: blocks of 1 / 7 / 64 / 512 / 4096 play one stream under a blend (" + std::to_string(ev) + " events; sets of 2, 3 and 2 entries with a bank pattern, a set dropped for `pattern`, a corner rewritten at sample 9000, a Panic)");
  check(n1ok, "N1: every note ends exactly once at each block size under the same session");
}

// ====================================================================== B8: A1 under a blend
void testAlloc() {
  std::puts("B8: A1 under a blend");
  auto allocs = [](const Plant& pl) {
    Session s = changingSession(pl);
    s.countAllocs = true;
    return runOnce(s, 64).allocs;
  };
  const std::int64_t ap = allocs({"allocInProcess"}), as = allocs({"allocInSettings"});
  plant(ap > 0, "A1 detects an allocation in process() under a blend: " + std::to_string(ap) + " calls");
  plant(as > 0, "A1 detects an allocation when a set changes (a discrete setting): " + std::to_string(as) + " calls");
  const std::int64_t n = allocs({});
  check(n == 0, "A1: " + std::to_string(n) + " operator-new calls inside process() over a session whose set changes five times and whose corners are rewritten");
}

}  // namespace

void runBlendTests() {
  const bool wasEnabled = digestLog().enabled;
  digestLog().enabled = false;
  const int before = tally().pass + tally().fail;
  std::printf("the pattern blend (ARP_BLEND), sizeof(Core) = %zu B, sizeof(Settings) = %zu B\n", sizeof(Core), sizeof(Settings));
  testSingleEntry();
  testSavedEqualsLive();
  testSharedLayers();
  testOperator();
  testZeroWeight();
  testChance();
  testHold();
  testRepeats();
  testN1G1();
  testAlloc();
  testEpoch();
  std::printf("the pattern blend: %d checks (plants included)\n", tally().pass + tally().fail - before);
  digestLog().enabled = wasEnabled;
}

}  // namespace arp_test

#else
namespace arp_test {
void runBlendTests() {}
}
#endif
