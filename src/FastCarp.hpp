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
    FastCARP(double vehicleCapacity, double alpha, int psi, int maxVehicles = -1);
    // Load instance, run heuristic until runtimeLimit (seconds); keeps best solution.
    bool run(const std::string& instanceFile, double runtimeLimit);
    // Run on already-loaded graph (for batch: caller loads with name/optimal, then calls this).
    bool runLoaded(const Digraph& graph, int depot, double runtimeLimit);
    // After run()/runLoaded(), access best solution (empty if run failed or no required arcs).
    const std::vector<Route>& getBestRoutes() const { return bestRoutes_; }
    double getBestCost() const { return bestCost_; }
    double getGiantTourCost() const { return giantTourCost_; }
    double getInitialSolutionCost() const { return initialSolutionCost_; }
    int getDepot() const { return depot_; }
    const Digraph& getGraph() const { return G; }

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
    double giantTourCost_ = 0.0;
    double initialSolutionCost_ = 0.0;
    int depot_ = 0;
    int maxVehicles_ = -1;

    OptimiseDistricts optimiser_;
    CutLimit cutter_;

    void computeCurrentSolution(std::vector<Route>& outRoutes, double& outCost) const;
    bool solveFromGraph(double runtimeLimit);
};


