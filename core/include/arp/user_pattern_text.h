// arp/user_pattern_text.h - the user pattern's TEXT: `arp-user-pattern/1` JSON, read and written by the core (D-065).
//
// WHY the core owns it. horde saves a player's own pattern as this text, embedded by value in Arp's module preset, and never parses it
// (horde seq 10). Core::setUserPattern takes a struct, so without a reader here a saved pattern could not load in horde 1.0, and a
// reader on horde's side would be a second implementation of one format. The lab reads and writes the same text (lab/arp-lab.html,
// `checkFormat` / `normalizePattern` / `toFile`); tests/core/user_pattern_known.txt pins the two to the same answers.
//
// Off the audio thread, always: both functions allocate. `Core::process` never touches this file. Standard library only.
//
// READING follows SPEC 4.6's format rules exactly:
//   - unknown fields are ignored (they are still parsed, so the text must be JSON all the way through);
//   - `format` must be the string "arp-user-pattern/1", anything else is refused, and so is a text with no `steps[]`;
//   - `steps` are padded with the step defaults or truncated to `length`; `length` clamps to 1..16 (absent: the number of steps;
//     present but not a JSON number: 1, as the lab reads it);
//   - every field is validated by Core::setUserPattern's own function (validatedUserPattern, pattern.h): numbers are rounded half up
//     and clamped, a field of the wrong type (a string, array, null; for a boolean anything but true/false) or an invalid one takes
//     its default. The lab's reader is the same, since D-067 (it once coerced JavaScript-style);
//   - `pick` is the string "order" | "low" | "high" | "chord", or an integer 1..8 (3 and 3.0 and 3e0, not "3"); anything else is
//     read as "order" (SPEC 4.6).
// A refusal carries its reason and never a crash: the text is bounded (kMaxUserPatternTextBytes), nesting is bounded
// (kMaxUserPatternDepth), numbers are converted without overflow, and an allocation failure (std::bad_alloc) on the READ path is a refusal, not an exception (the writer is not guarded: a huge name can still throw from it;
// with exceptions off there is nothing to catch).
// Strings must be valid UTF-8; an escaped lone surrogate is refused (it has no UTF-8 form); so is a text with a trailing NUL byte (it is
// not whitespace). A UTF-8 byte-order mark at the start is skipped.
//
// WRITING emits the CANONICAL form, byte-for-byte the lab's export (`JSON.stringify(toFile(name), null, 2)`):
//   - keys in the order format, name, [saved,] length, step_size, step_unit, steps; two-space indent; no trailing newline;
//   - only the step fields that differ from the step defaults, in the order on, tie, vel, gate, step, prob, ratchet, trig, pick;
//     a plain step is `{}`;
//   - `pick` as an integer 1..8 or the strings low / high / chord, and omitted for `order`;
//   - strings escaped as JSON.stringify does (\" \\ \b \f \n \r \t, other control characters as \u00xx in lower case, everything
//     else raw), with invalid UTF-8 in `name` replaced by U+FFFD so the output is always valid text;
//   - `name` trimmed and cut exactly as the reader cuts it (JavaScript's trim set, at most 60 UTF-16 units, a cut inside a surrogate pair
//     drops the pair, trimmed again after the cut, "Untitled" when nothing is left), as the lab's cutName does for its Export and Save.
// The pattern is validated first (a struct out of range writes what setUserPattern would keep). `saved` is the lab's export date:
// the core reads no clock, so it is written only when the caller passes one (horde passes none; the lab's date is ignored on read).
// Because the writer cuts the name as the reader does, write(read(write(p, n), ...).pattern, ...name) == write(p, n) for every name n
// (with `saved` empty: the reader does not return `saved`, so a text written with one is not reproduced byte for byte).
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "arp/pattern.h"

namespace arp {

inline constexpr const char* kUserPatternFormat = "arp-user-pattern/1";
inline constexpr std::size_t kMaxUserPatternTextBytes = 65536;   // a pattern is a few KB; a bigger text is refused before it is parsed
inline constexpr int kMaxUserPatternDepth = 32;                  // containers nested deeper are refused (the parser recurses)
inline constexpr int kMaxUserPatternNameUnits = 60;              // the lab's name limit, counted in UTF-16 code units as JavaScript counts them

struct UserPatternRead {
  bool ok = false;
  UserPattern pattern{};   // validated; the default pattern when !ok
  std::string name;        // trimmed, at most 60 UTF-16 units, "Untitled" when absent or blank; empty when !ok
  std::string reason;      // why the text was refused; empty when ok
};

UserPatternRead readUserPattern(std::string_view text);
std::string writeUserPattern(const UserPattern& pattern, std::string_view name, std::string_view saved = {});

#ifdef ARP_PLANTS
// TEST-ONLY fault switches (the charter's planted controls), one per rule of the reader and the writer; compiled in only by the
// test targets, as core.h's Plants. Each makes the code wrong in exactly the way a named check must catch.
struct UserTextPlants {
  bool acceptAnyFormat = false;       // a `format` other than arp-user-pattern/1 is accepted
  bool unknownFieldFatal = false;     // an unknown field refuses the text
  bool lengthFromSteps = false;       // `length` ignored: the number of steps decides (no truncation)
  bool noPad = false;                 // a missing step is "off" instead of the step defaults
  bool noValidate = false;            // no clamping: setUserPattern's rules are not applied
  bool pickStringDigits = false;      // the string "3" is read as pick 3
  bool wrongTypeFatal = false;        // a field of the wrong type refuses the text instead of taking its default
  bool noRound = false;               // numbers are truncated, not rounded half up
  bool nonFiniteClamps = false;       // a number too large for a double clamps to the range's end instead of taking the default
  bool noDepthLimit = false;          // nesting is unbounded
  bool noInputCap = false;            // the text size is unbounded
  bool noUtf8Check = false;           // invalid UTF-8 in a string is accepted
  bool eofClosesContainers = false;   // a text that ends inside an object or array is accepted as if closed
  bool trailingGarbageOk = false;     // text after the JSON value is ignored
  bool noNameCap = false;             // the name is not cut to 60 UTF-16 units
  bool writeAllFields = false;        // the writer emits every step field, not only those that differ from the defaults
  bool writeNoEscape = false;         // the writer does not escape the name
  bool writeNoValidate = false;       // the writer writes the struct as given, out of range and all
  bool noBomSkip = false;             // a UTF-8 byte-order mark is not skipped (the text is refused)
  bool splitSurrogatePair = false;    // a name cut inside a surrogate pair keeps a stand-in for the half instead of dropping the pair
  bool acceptLoneSurrogate = false;   // an escaped lone surrogate is read as U+FFFD instead of refused
};
UserPatternRead readUserPattern(std::string_view text, const UserTextPlants& plants);
std::string writeUserPattern(const UserPattern& pattern, std::string_view name, std::string_view saved, const UserTextPlants& plants);
#endif

}  // namespace arp
