// ======================= Split.hpp =======================
#pragma once
#include <vector>
#include "Types.hpp"
#include "Digraph.hpp"

class Split {
public:
    Split(double capacity);
    std::vector<Route> splitRoute(const Route& route, const Digraph& G);

private:
    double W;
};


