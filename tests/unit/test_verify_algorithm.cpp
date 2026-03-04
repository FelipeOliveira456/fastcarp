// Verify FastCARP produces a feasible solution on tests/fixtures/verify.ben
#include "catch2.hpp"
#include "InstanceLoader.hpp"
#include "FastCarp.hpp"
#include "Digraph.hpp"
#include <set>
#include <cmath>

TEST_CASE("FastCARP on verify.ben produces feasible solution", "[verify_algorithm]") {
    Digraph G;
    int depot = 0;
    double fileCap = 0;
    REQUIRE(loadInstance("tests/fixtures/verify.ben", G, depot, fileCap));

    int numRequired = 0;
    for (const auto& a : G.arcs)
        if (a.required) ++numRequired;
    REQUIRE(numRequired >= 1);

    double capacity = 8.0;
    FastCARP fastcarp(capacity, 1.0, 3);
    REQUIRE(fastcarp.run("tests/fixtures/verify.ben", 0.0));

    const auto& routes = fastcarp.getBestRoutes();
    double totalCost = fastcarp.getBestCost();

    REQUIRE(!routes.empty());
    REQUIRE(totalCost >= 0.0);

    std::set<int> covered;
    for (const auto& r : routes) {
        REQUIRE(r.demand <= capacity + 1e-9);
        for (int aIdx : r.arcs) {
            REQUIRE(aIdx >= 0);
            REQUIRE(static_cast<size_t>(aIdx) < G.arcs.size());
            REQUIRE(G.arcs[aIdx].required);
            covered.insert(aIdx);
        }
    }

    REQUIRE(covered.size() == static_cast<size_t>(numRequired));
    for (int i = 0; i < numRequired; ++i)
        REQUIRE(covered.count(i) == 1u);

    double sumDuration = 0.0;
    for (const auto& r : routes)
        sumDuration += r.duration;
    REQUIRE(std::abs(sumDuration - totalCost) < 1e-9);
}

TEST_CASE("FastCARP on verify.ben with --time runs and stays feasible", "[verify_algorithm]") {
    Digraph G;
    int depot = 0;
    double fileCap = 0;
    REQUIRE(loadInstance("tests/fixtures/verify.ben", G, depot, fileCap));

    double capacity = 8.0;
    FastCARP fastcarp(capacity, 1.0, 2);
    REQUIRE(fastcarp.run("tests/fixtures/verify.ben", 0.5));

    const auto& routes = fastcarp.getBestRoutes();
    int numRequired = 0;
    for (const auto& a : G.arcs) if (a.required) ++numRequired;

    std::set<int> covered;
    for (const auto& r : routes) {
        REQUIRE(r.demand <= capacity + 1e-9);
        for (int aIdx : r.arcs) {
            if (static_cast<size_t>(aIdx) < G.arcs.size() && G.arcs[aIdx].required)
                covered.insert(aIdx);
        }
    }
    REQUIRE(covered.size() == static_cast<size_t>(numRequired));
}

TEST_CASE("FastCARP on gdb1.ben (benchmark) produces feasible solution", "[verify_algorithm][gdb1]") {
    Digraph G;
    int depot = 0;
    double fileCap = 0;
    REQUIRE(loadInstance("tests/fixtures/gdb1.ben", G, depot, fileCap));

    int numRequired = 0;
    for (const auto& a : G.arcs)
        if (a.required) ++numRequired;
    REQUIRE(numRequired == 22);

    double capacity = 5.0;  // CAPACIDAD from gdb1
    FastCARP fastcarp(capacity, 1.0, 5);
    REQUIRE(fastcarp.run("tests/fixtures/gdb1.ben", 0.0));

    const auto& routes = fastcarp.getBestRoutes();
    double totalCost = fastcarp.getBestCost();

    REQUIRE(!routes.empty());
    REQUIRE(totalCost >= 0.0);

    std::set<int> coveredRequired;
    for (const auto& r : routes) {
        REQUIRE(r.demand <= capacity + 1e-9);
        for (int aIdx : r.arcs) {
            if (aIdx >= 0 && aIdx < numRequired)
                coveredRequired.insert(aIdx);
        }
    }
    REQUIRE(coveredRequired.size() == static_cast<size_t>(numRequired));
    for (int i = 0; i < numRequired; ++i)
        REQUIRE(coveredRequired.count(i) == 1u);

    // Lower bound: total cost must be >= sum of costs of all required arcs (COSTE_TOTAL_REQ = 252 for gdb1)
    double requiredCostSum = 0.0;
    for (int i = 0; i < numRequired; ++i)
        requiredCostSum += G.arcs[i].cost;
    REQUIRE(totalCost >= requiredCostSum - 1e-9);

    // Cost consistency: sum of route durations == totalCost
    double sumDurations = 0.0;
    for (const auto& r : routes) sumDurations += r.duration;
    REQUIRE(std::abs(sumDurations - totalCost) < 1e-9);
}

TEST_CASE("FastCARP on gdb2.ben (benchmark) feasible and within bounds", "[verify_algorithm][gdb2]") {
    Digraph G;
    int depot = 0;
    double fileCap = 0;
    REQUIRE(loadInstance("tests/fixtures/gdb2.ben", G, depot, fileCap));

    int numRequired = 0;
    for (const auto& a : G.arcs)
        if (a.required) ++numRequired;
    REQUIRE(numRequired == 26);

    double capacity = 5.0;
    FastCARP fastcarp(capacity, 1.0, 5);
    REQUIRE(fastcarp.run("tests/fixtures/gdb2.ben", 0.0));

    const auto& routes = fastcarp.getBestRoutes();
    double totalCost = fastcarp.getBestCost();

    double requiredCostSum = 0.0;
    for (int i = 0; i < numRequired; ++i)
        requiredCostSum += G.arcs[i].cost;
    REQUIRE(requiredCostSum >= 290.0);  // COSTE_TOTAL_REQ = 291
    REQUIRE(totalCost >= requiredCostSum - 1e-9);

    const double upperBound = 10000.0;  // COMENTARIO in gdb2.dat
    REQUIRE(totalCost <= upperBound + 1e-9);

    std::set<int> coveredRequired;
    for (const auto& r : routes) {
        REQUIRE(r.demand <= capacity + 1e-9);
        for (int aIdx : r.arcs)
            if (aIdx >= 0 && aIdx < numRequired)
                coveredRequired.insert(aIdx);
    }
    REQUIRE(coveredRequired.size() == static_cast<size_t>(numRequired));
}
