#pragma once

#include <string>
#include <unordered_map>
#include <vector>

enum class CompType { R, C, L, V, I };

inline char type_letter(CompType t) {
    switch (t) {
        case CompType::R: return 'R';
        case CompType::C: return 'C';
        case CompType::L: return 'L';
        case CompType::V: return 'V';
        case CompType::I: return 'I';
    }
    return '?';
}

struct Component {
    CompType type;
    std::string name;  // lowercase, e.g. "r1"
    int a;             // first / positive node (0 = ground)
    int b;             // second / negative node
    double value;      // ohms, farads, henries, volts or amps
};

// Plain data produced by the parser. It knows nothing about matrices;
// the MNA builder (stage 1b) is the only thing that reads it.
struct Circuit {
    std::vector<Component> comps;

    // Node 0 is always ground. "0" and "gnd" both map to it.
    std::vector<std::string> node_names{"0"};
    std::unordered_map<std::string, int> node_ids{{"0", 0}};

    // From ".tran <tstep> <tstop>"
    bool has_tran = false;
    double t_step = 0.0;
    double t_end = 0.0;

    // Number of nodes, ground included.
    int num_nodes() const { return static_cast<int>(node_names.size()); }

    // Return the id for a node name, creating it the first time it is seen.
    int node(const std::string& name) {
        const std::string key = (name == "gnd") ? "0" : name;
        auto it = node_ids.find(key);
        if (it != node_ids.end()) return it->second;
        const int id = static_cast<int>(node_names.size());
        node_ids.emplace(key, id);
        node_names.push_back(key);
        return id;
    }

    // Voltage sources and inductors each add a branch-current unknown to MNA.
    int num_branch_unknowns() const {
        int n = 0;
        for (const Component& c : comps)
            if (c.type == CompType::V || c.type == CompType::L) ++n;
        return n;
    }

    // Size of the MNA system: one unknown per non-ground node + branch currents.
    int mna_size() const { return (num_nodes() - 1) + num_branch_unknowns(); }
};
