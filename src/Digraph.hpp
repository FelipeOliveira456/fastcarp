#pragma once

#include <vector>

// Arc: directed edge; demand used for capacity constraint (per spec).
// cost = traversal cost; serviceCost = cost when serving (required arcs/edges only; non-required have no service).
// oneWay: true = unidirectional (only from→to); inversion (Switch) not allowed when segment contains oneWay.
struct Arc {
    int from;
    int to;
    double cost;         // traversal cost
    double demand;       // used for capacity (sum per route <= W); 0 for non-required
    double serviceCost = 0;  // cost when serving this arc; for non-required use 0 (no service)
    bool required;
    bool oneWay = false;
};

struct Digraph {
    int n;
    std::vector<Arc> arcs;
    std::vector<std::vector<int>> outAdj;
};
