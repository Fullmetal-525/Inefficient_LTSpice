#pragma once

#include <string>

// Parse a SPICE-style number: "4.7k", "10u", "1meg", "1e-3", "10uF", "5V".
//
// Scale suffixes (case-insensitive):
//   t=1e12  g=1e9  meg=1e6  k=1e3  m=1e-3  u=1e-6  n=1e-9  p=1e-12  f=1e-15
// Note the SPICE quirks: "m" is MILLI (not mega) and "f" is FEMTO, so "1F"
// is one femto-unit, not one farad. Any letters after the scale are treated
// as a unit label and ignored ("10uF" == "10u", "1kohm" == "1k").
// The "mil" suffix is rejected rather than silently misread as milli.
//
// Throws std::invalid_argument on malformed input.
double parse_value(const std::string& text);
