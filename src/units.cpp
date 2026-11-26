#include "units.hpp"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <stdexcept>

double parse_value(const std::string& text) {
    std::string s;
    s.reserve(text.size());
    for (char ch : text) s += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));

    if (s.empty()) throw std::invalid_argument("empty value");

    // Require a plain decimal number up front. This stops strtod from
    // accepting things SPICE never means: "inf", "nan", hex floats like "0x10".
    size_t i = 0;
    if (s[i] == '+' || s[i] == '-') ++i;
    if (i >= s.size() || !(std::isdigit(static_cast<unsigned char>(s[i])) || s[i] == '.'))
        throw std::invalid_argument("not a number: '" + text + "'");
    if (s.find('x') != std::string::npos)
        throw std::invalid_argument("not a number: '" + text + "'");

    char* end = nullptr;
    const double base = std::strtod(s.c_str(), &end);
    if (end == s.c_str())
        throw std::invalid_argument("not a number: '" + text + "'");

    const std::string suffix(end);
    double scale = 1.0;
    size_t used = 0;

    if (suffix.compare(0, 3, "meg") == 0) {
        scale = 1e6;
        used = 3;
    } else if (suffix.compare(0, 3, "mil") == 0) {
        throw std::invalid_argument("the 'mil' suffix is not supported: '" + text + "'");
    } else if (!suffix.empty()) {
        switch (suffix[0]) {
            case 't': scale = 1e12;  used = 1; break;
            case 'g': scale = 1e9;   used = 1; break;
            case 'k': scale = 1e3;   used = 1; break;
            case 'm': scale = 1e-3;  used = 1; break;
            case 'u': scale = 1e-6;  used = 1; break;
            case 'n': scale = 1e-9;  used = 1; break;
            case 'p': scale = 1e-12; used = 1; break;
            case 'f': scale = 1e-15; used = 1; break;
            default: break;  // no scale letter, rest is a unit label
        }
    }

    // Whatever is left must be a plain unit label (letters only).
    for (size_t k = used; k < suffix.size(); ++k) {
        if (!std::isalpha(static_cast<unsigned char>(suffix[k])))
            throw std::invalid_argument("not a number: '" + text + "'");
    }

    const double value = base * scale;
    if (!std::isfinite(value))
        throw std::invalid_argument("value out of range: '" + text + "'");
    return value;
}
