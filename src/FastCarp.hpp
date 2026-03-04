// ======================= FastCARP.hpp =======================
#pragma once
#include <vector>
#include <unordered_set>
#include <string>
#include "Types.hpp"
#include "Digraph.hpp"
#include "CreateGiantTour.hpp"
#include "CreateDistricts.hpp"
#include "OptimiseDistricts.hpp"
#include "MergeDistricts.hpp"
#include "SeparateDistrict.hpp"
#include "CutLimit.hpp"

class FastCARP {
public:
    FastCARP(double vehicleCapacity, double alpha, int psi);
    // Load instance, run heuristic until runtimeLimit (seconds); keeps best solution.
    bool run(const std::string& instanceFile, double runtimeLimit);
    // After run(), access best solution (empty if run failed or no required arcs).
    const std::vector<Route>& getBestRoutes() const { return bestRoutes_; }
    double getBestCost() const { return bestCost_; }

private:
    double W;
    double alpha;
    int psi;

    Digraph G;
    GiantTour giantTour;
    std::vector<District> districts;
    std::unordered_set<int> U;

    std::vector<Route> bestRoutes_;
    double bestCost_;

    OptimiseDistricts optimiser_;
    CutLimit cutter_;

    void computeCurrentSolution(std::vector<Route>& outRoutes, double& outCost) const;
};


