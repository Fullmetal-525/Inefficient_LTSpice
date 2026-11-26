#include "parser.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <unordered_set>
#include <vector>

#include "units.hpp"

ParseError::ParseError(int line, const std::string& msg)
    : std::runtime_error(line > 0 ? "line " + std::to_string(line) + ": " + msg : msg),
      line_(line) {}

namespace {

struct Line {
    int number;        // 1-based line number where this logical line starts
    std::string text;  // comments stripped, continuations joined
};

std::string to_lower(std::string s) {
    for (char& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::vector<std::string> tokenize(const std::string& text) {
    std::vector<std::string> tokens;
    std::istringstream ss(text);
    std::string tok;
    while (ss >> tok) tokens.push_back(to_lower(tok));
    return tokens;
}

// Strip comments, skip blanks, and join '+' continuation lines.
std::vector<Line> read_logical_lines(std::istream& in) {
    std::vector<Line> lines;
    std::string raw;
    int n = 0;
    while (std::getline(in, raw)) {
        ++n;
        std::string s = trim(raw);  // trim also removes a trailing '\r'
        if (s.empty() || s[0] == '*') continue;
        const size_t semi = s.find(';');
        if (semi != std::string::npos) s = trim(s.substr(0, semi));
        if (s.empty()) continue;

        if (s[0] == '+') {
            if (lines.empty())
                throw ParseError(n, "continuation line '+' has nothing to continue");
            lines.back().text += " " + s.substr(1);
        } else {
            lines.push_back({n, s});
        }
    }
    return lines;
}

double value_or_throw(int line, const std::string& tok) {
    try {
        return parse_value(tok);
    } catch (const std::invalid_argument& e) {
        throw ParseError(line, e.what());
    }
}

void parse_component(Circuit& c, const Line& ln, const std::vector<std::string>& tok,
                     std::unordered_set<std::string>& seen) {
    const std::string& name = tok[0];

    CompType type;
    switch (name[0]) {
        case 'r': type = CompType::R; break;
        case 'c': type = CompType::C; break;
        case 'l': type = CompType::L; break;
        case 'v': type = CompType::V; break;
        case 'i': type = CompType::I; break;
        default:
            throw ParseError(ln.number, "unsupported element '" + name +
                                            "' (supported so far: R, C, L, V, I)");
    }

    // "Rname n1 n2 value", or for sources also "Vname n+ n- DC value".
    std::string value_tok;
    if (tok.size() == 4) {
        value_tok = tok[3];
    } else if (tok.size() == 5 && tok[3] == "dc" &&
               (type == CompType::V || type == CompType::I)) {
        value_tok = tok[4];
    } else {
        throw ParseError(ln.number, "expected '" + name + " <node> <node> <value>'");
    }

    const double value = value_or_throw(ln.number, value_tok);

    if (type == CompType::R && value <= 0.0)
        throw ParseError(ln.number, "resistance must be positive in '" + name + "'");
    if (type == CompType::C && value <= 0.0)
        throw ParseError(ln.number, "capacitance must be positive in '" + name + "'");
    if (type == CompType::L && value <= 0.0)
        throw ParseError(ln.number, "inductance must be positive in '" + name + "'");

    if (!seen.insert(name).second)
        throw ParseError(ln.number, "duplicate component name '" + name + "'");

    const int a = c.node(tok[1]);
    const int b = c.node(tok[2]);
    if (a == b)
        throw ParseError(ln.number, "both terminals of '" + name + "' are on the same node");

    c.comps.push_back({type, name, a, b, value});
}

// Returns true when parsing should stop (".end").
bool parse_directive(Circuit& c, const Line& ln, const std::vector<std::string>& tok) {
    const std::string& d = tok[0];

    if (d == ".end") return true;
    if (d == ".op") return false;

    if (d == ".tran") {
        if (tok.size() < 3) throw ParseError(ln.number, ".tran needs: .tran <tstep> <tstop>");
        const double step = value_or_throw(ln.number, tok[1]);
        const double stop = value_or_throw(ln.number, tok[2]);
        if (step <= 0.0 || stop <= 0.0)
            throw ParseError(ln.number, ".tran times must be positive");
        if (step > stop) throw ParseError(ln.number, ".tran step is larger than the stop time");
        c.has_tran = true;
        c.t_step = step;
        c.t_end = stop;
        return false;
    }

    throw ParseError(ln.number, "unsupported directive '" + d + "'");
}

}  // namespace

Circuit parse_netlist(std::istream& in) {
    Circuit c;
    std::unordered_set<std::string> seen;

    for (const Line& ln : read_logical_lines(in)) {
        const std::vector<std::string> tok = tokenize(ln.text);
        if (tok[0][0] == '.') {
            if (parse_directive(c, ln, tok)) break;
        } else {
            parse_component(c, ln, tok, seen);
        }
    }

    if (c.comps.empty()) throw ParseError(0, "netlist has no components");

    const bool grounded = std::any_of(c.comps.begin(), c.comps.end(),
                                      [](const Component& k) { return k.a == 0 || k.b == 0; });
    if (!grounded)
        throw ParseError(0, "no ground reference: connect something to node 0 (or 'gnd')");

    return c;
}

Circuit parse_netlist_string(const std::string& text) {
    std::istringstream ss(text);
    return parse_netlist(ss);
}

Circuit parse_netlist_file(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw ParseError(0, "cannot open '" + path + "'");
    return parse_netlist(f);
}
