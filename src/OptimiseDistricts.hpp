// ======================= OptimiseDistricts.hpp =======================
#pragma once
#include <vector>
#include <unordered_set>
#include "Types.hpp"
#include "Digraph.hpp"
#include "Paste.hpp"
#include "Switch.hpp"
#include "Shorten.hpp"
#include "CutLimit.hpp"
#include "Split.hpp"

class OptimiseDistricts {
public:
    OptimiseDistricts(int psi, double capacity, double alpha);
    std::vector<Route> run(GiantTour& gt, const District& district, const Digraph& G, std::unordered_set<int>& U);

private:
    int iterations;
    double W;
    double alpha;
    CutLimit cutter;
    Split splitter;
};


