// ======================= CreateGiantTour.hpp =======================
#pragma once

#include <vector>
#include <limits>
#include "Digraph.hpp"
#include "Types.hpp"

class CreateGiantTour {
public:
    explicit CreateGiantTour(Digraph& g);
    // Builds giant tour; on disconnected required components (no path), returns empty and sets error message.
    GiantTour build();

private:
    Digraph& G;

    void mergeDeadEndChains();

    void buildRequiredComponents(std::vector<int>& compOf,
                                 int& numComps, int nNodes);

    bool connectComponents(const std::vector<int>& compOf,
                           int numComps, int nNodes);

    void balanceDirectedDegrees(int nNodes);

    GiantTour runHierholzer(int nNodes);

    double shortestPathCost(int u, int v) const;
    std::vector<int> shortestPathArcs(int u, int v) const;
};



