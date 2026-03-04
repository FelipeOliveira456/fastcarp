#pragma once

#include <vector>

// Arc: directed edge; demand used for capacity constraint (per spec).
// oneWay: true = unidirectional (only from→to); false = bidirectional (default, backward compatible).
struct Arc {
    int from;
    int to;
    double cost;
    double demand;   // used for capacity (sum per route <= W)
    bool required;
    bool oneWay = false;  // unidirectional arc: inversion (Switch) not allowed when segment contains oneWay
};

struct Digraph {
    int n;
    std::vector<Arc> arcs;
    std::vector<std::vector<int>> outAdj;
};
