// ======================= CutLimit.hpp =======================
#pragma once
#include <vector>
#include "Types.hpp"
#include "Digraph.hpp"

class CutLimit {
public:
    CutLimit(double capacity, double alpha);
    std::vector<Route> splitDistrict(const GiantTour& gt,
                                     const District& district,
                                     const Digraph& G) const;

private:
    double W;
    double alpha;
};
