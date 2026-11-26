// Dependency-free tests for the units and parser modules.
// Run with: ctest --test-dir build   (or ./build/test_parser)

#include <cmath>
#include <iostream>
#include <string>

#include "parser.hpp"
#include "units.hpp"

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            ++g_failures;                                                        \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #cond \
                      << "\n";                                                   \
        }                                                                        \
    } while (0)

static bool close(double a, double b) {
    if (b == 0.0) return a == 0.0;
    return std::fabs(a - b) <= 1e-9 * std::fabs(b);
}

static void check_value(const std::string& text, double expected, int src_line) {
    ++g_checks;
    try {
        const double got = parse_value(text);
        if (!close(got, expected)) {
            ++g_failures;
            std::cerr << "test_parser.cpp:" << src_line << ": parse_value(\"" << text
                      << "\") = " << got << ", expected " << expected << "\n";
        }
    } catch (const std::exception& e) {
        ++g_failures;
        std::cerr << "test_parser.cpp:" << src_line << ": parse_value(\"" << text
                  << "\") threw: " << e.what() << "\n";
    }
}

static void check_value_throws(const std::string& text, int src_line) {
    ++g_checks;
    try {
        parse_value(text);
    } catch (const std::invalid_argument&) {
        return;
    }
    ++g_failures;
    std::cerr << "test_parser.cpp:" << src_line << ": parse_value(\"" << text
              << "\") should have thrown\n";
}

static void check_parse_error(const std::string& netlist, int line, const std::string& needle,
                              int src_line) {
    ++g_checks;
    try {
        parse_netlist_string(netlist);
    } catch (const ParseError& e) {
        const std::string msg = e.what();
        if (e.line() == line && msg.find(needle) != std::string::npos) return;
        ++g_failures;
        std::cerr << "test_parser.cpp:" << src_line << ": wrong error: \"" << msg
                  << "\" (line " << e.line() << "), wanted line " << line << " containing \""
                  << needle << "\"\n";
        return;
    }
    ++g_failures;
    std::cerr << "test_parser.cpp:" << src_line << ": expected a ParseError containing \""
              << needle << "\"\n";
}

#define CHECK_VALUE(text, expected) check_value(text, expected, __LINE__)
#define CHECK_VALUE_THROWS(text) check_value_throws(text, __LINE__)
#define CHECK_PARSE_ERROR(netlist, line, needle) \
    check_parse_error(netlist, line, needle, __LINE__)

static void test_units() {
    CHECK_VALUE("1k", 1e3);
    CHECK_VALUE("4.7k", 4.7e3);
    CHECK_VALUE("10u", 1e-5);
    CHECK_VALUE("1meg", 1e6);
    CHECK_VALUE("1MEG", 1e6);
    CHECK_VALUE("1m", 1e-3);  // milli, not mega
    CHECK_VALUE("100n", 1e-7);
    CHECK_VALUE("2.2p", 2.2e-12);
    CHECK_VALUE("10f", 1e-14);
    CHECK_VALUE("1g", 1e9);
    CHECK_VALUE("1t", 1e12);
    CHECK_VALUE("1e-3", 1e-3);
    CHECK_VALUE("5", 5.0);
    CHECK_VALUE("-2.5", -2.5);
    CHECK_VALUE("+7", 7.0);
    CHECK_VALUE(".5", 0.5);
    CHECK_VALUE("10uF", 1e-5);  // unit label ignored
    CHECK_VALUE("1kohm", 1e3);
    CHECK_VALUE("3.3V", 3.3);

    CHECK_VALUE_THROWS("");
    CHECK_VALUE_THROWS("abc");
    CHECK_VALUE_THROWS("k");
    CHECK_VALUE_THROWS("-");
    CHECK_VALUE_THROWS("1..2");
    CHECK_VALUE_THROWS("1k2");
    CHECK_VALUE_THROWS("0x10");
    CHECK_VALUE_THROWS("inf");
    CHECK_VALUE_THROWS("nan");
    CHECK_VALUE_THROWS("1mil");
}

static void test_voltage_divider() {
    const Circuit c = parse_netlist_string(
        "* voltage divider\n"
        "V1 in 0 5\n"
        "R1 in out 1k\n"
        "R2 out 0 1k\n"
        ".end\n");

    CHECK(c.comps.size() == 3);
    CHECK(c.num_nodes() == 3);  // ground, in, out
    CHECK(c.node_names[1] == "in");
    CHECK(c.node_names[2] == "out");

    CHECK(c.comps[0].type == CompType::V);
    CHECK(c.comps[0].a == 1 && c.comps[0].b == 0);
    CHECK(close(c.comps[0].value, 5.0));

    CHECK(c.comps[1].type == CompType::R);
    CHECK(c.comps[1].a == 1 && c.comps[1].b == 2);
    CHECK(close(c.comps[1].value, 1000.0));

    CHECK(c.comps[2].a == 2 && c.comps[2].b == 0);

    CHECK(!c.has_tran);
    CHECK(c.num_branch_unknowns() == 1);
    CHECK(c.mna_size() == 3);  // 2 node voltages + 1 source current
}

static void test_rc_with_tran() {
    const Circuit c = parse_netlist_string(
        "V1 in 0 DC 5\n"
        "R1 in out 1k\n"
        "C1 out 0 1u\n"
        ".tran 10u 5m\n"
        ".end\n");

    CHECK(c.comps.size() == 3);
    CHECK(c.comps[2].type == CompType::C);
    CHECK(close(c.comps[2].value, 1e-6));
    CHECK(c.has_tran);
    CHECK(close(c.t_step, 10e-6));
    CHECK(close(c.t_end, 5e-3));
}

static void test_syntax_features() {
    // Case-insensitive, "gnd" alias, inline comment, inductor + current source.
    const Circuit a = parse_netlist_string(
        "R1 IN OUT 1K ; inline comment\n"
        "L1 OUT GND 1m\n"
        "I1 GND IN 2m\n");
    CHECK(a.node_names[1] == "in");
    CHECK(a.comps[1].type == CompType::L && a.comps[1].b == 0);
    CHECK(a.comps[2].type == CompType::I && a.comps[2].a == 0);
    CHECK(close(a.comps[2].value, 2e-3));
    CHECK(a.num_branch_unknowns() == 1);  // only the inductor

    // '+' continuation line.
    const Circuit b = parse_netlist_string(
        "R1 in\n"
        "+ out 1k\n"
        "V1 in 0 1\n");
    CHECK(b.comps.size() == 2);
    CHECK(b.comps[0].b == 2);
    CHECK(close(b.comps[0].value, 1000.0));

    // Nothing after .end is read; .op is accepted and ignored.
    const Circuit c = parse_netlist_string(
        "R1 a 0 1k\n"
        ".op\n"
        ".end\n"
        "GARBAGE x y z\n");
    CHECK(c.comps.size() == 1);
    CHECK(!c.has_tran);

    // Windows line endings.
    const Circuit d = parse_netlist_string("R1 a 0 1k\r\nV1 a 0 1\r\n");
    CHECK(d.comps.size() == 2);
}

static void test_errors() {
    CHECK_PARSE_ERROR("R1 a 0 1k\nD1 a 0 dmod\n", 2, "unsupported element");
    CHECK_PARSE_ERROR("R1 a 0 -5\n", 1, "positive");
    CHECK_PARSE_ERROR("C1 a 0 0\n", 1, "positive");
    CHECK_PARSE_ERROR("R1 a 0 1k\nR1 b 0 2k\n", 2, "duplicate");
    CHECK_PARSE_ERROR("R1 a b 1k\n", 0, "no ground");
    CHECK_PARSE_ERROR("R1 a 0 abc\n", 1, "not a number");
    CHECK_PARSE_ERROR("R1 a a 1k\n", 1, "same node");
    CHECK_PARSE_ERROR("R1 a 0\n", 1, "expected");
    CHECK_PARSE_ERROR("R1 a 0 1k extra\n", 1, "expected");
    CHECK_PARSE_ERROR("R1 a 0 1k\n.tran 1u\n", 2, ".tran needs");
    CHECK_PARSE_ERROR("R1 a 0 1k\n.tran 5m 1m\n", 2, "larger than");
    CHECK_PARSE_ERROR(".foo\n", 1, "unsupported directive");
    CHECK_PARSE_ERROR("", 0, "no components");
    CHECK_PARSE_ERROR("* only a comment\n", 0, "no components");
    CHECK_PARSE_ERROR("+ R1 a 0 1k\n", 1, "continuation");

    // Line numbers count comment and blank lines too.
    CHECK_PARSE_ERROR("* title\n\nR1 a 0 1k\n\nQ1 a 0 b\n", 5, "unsupported element");
}

int main() {
    test_units();
    test_voltage_divider();
    test_rc_with_tran();
    test_syntax_features();
    test_errors();

    std::cout << g_checks << " checks, " << g_failures << " failed\n";
    return g_failures == 0 ? 0 : 1;
}
