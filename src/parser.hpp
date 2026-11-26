#pragma once

#include <istream>
#include <stdexcept>
#include <string>

#include "netlist.hpp"

// Thrown for any problem in a netlist. line() is 1-based, or 0 when the
// problem is about the netlist as a whole (e.g. no ground node).
class ParseError : public std::runtime_error {
public:
    ParseError(int line, const std::string& msg);
    int line() const { return line_; }

private:
    int line_;
};

// Supported syntax (case-insensitive):
//   * comment line          ; inline comment
//   + continuation of the previous line
//   Rname n1 n2 value       (also C, L)
//   Vname n+ n- [DC] value  (also I)
//   .tran tstep tstop
//   .op                     (accepted, ignored)
//   .end                    (stops parsing)
// Node "0" or "gnd" is ground.
Circuit parse_netlist(std::istream& in);
Circuit parse_netlist_string(const std::string& text);
Circuit parse_netlist_file(const std::string& path);
