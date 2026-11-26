#include <iomanip>
#include <iostream>

#include "parser.hpp"

static void print_summary(const Circuit& c, const char* path) {
    std::cout << "Parsed " << path << "\n";

    std::cout << "  nodes (" << c.num_nodes() << "):";
    for (const std::string& n : c.node_names) std::cout << " " << n;
    std::cout << "\n";

    std::cout << "  components (" << c.comps.size() << "):\n";
    for (const Component& k : c.comps) {
        std::cout << "    " << std::left << std::setw(6) << k.name << type_letter(k.type) << "  "
                  << std::setw(6) << c.node_names[k.a] << "-> " << std::setw(6)
                  << c.node_names[k.b] << std::setprecision(6) << k.value << "\n";
    }

    if (c.has_tran)
        std::cout << "  .tran step=" << c.t_step << " stop=" << c.t_end << "\n";

    std::cout << "  MNA size: " << c.mna_size() << " (" << (c.num_nodes() - 1)
              << " node voltages + " << c.num_branch_unknowns() << " branch currents)\n";
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: " << argv[0] << " <netlist.cir>\n";
        return 2;
    }
    try {
        const Circuit c = parse_netlist_file(argv[1]);
        print_summary(c, argv[1]);
    } catch (const std::exception& e) {
        std::cerr << argv[1] << ": " << e.what() << "\n";
        return 1;
    }
    return 0;
}
