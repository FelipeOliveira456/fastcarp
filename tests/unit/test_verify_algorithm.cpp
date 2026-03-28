// Verify FastCARP produces feasible solution on .dat instances
#include "catch2.hpp"
#include "InstanceLoader.hpp"
#include "FastCarp.hpp"
#include "RouteSerialization.hpp"
#include "Digraph.hpp"
#include <set>
#include <cmath>
#include <filesystem>

TEST_CASE("FastCARP on small.dat produces feasible solution", "[verify_algorithm]") {
    Digraph G;
    int depot = 0;
    double fileCap = 0;
    REQUIRE(loadInstance("tests/fixtures/small.dat", G, depot, fileCap));

    std::vector<int> requiredIndices;
    for (size_t i = 0; i < G.arcs.size(); ++i)
        if (G.arcs[i].required) requiredIndices.push_back(static_cast<int>(i));
    REQUIRE(requiredIndices.size() == 3u);

    double capacity = 10.0;
    FastCARP fastcarp(capacity, 1.0, 3);
    REQUIRE(fastcarp.run("tests/fixtures/small.dat", 0.0));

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
            if (G.arcs[aIdx].required)
                covered.insert(aIdx);
        }
    }

    REQUIRE(covered.size() == requiredIndices.size());
    for (int idx : requiredIndices)
        REQUIRE(covered.count(idx) == 1u);

    double sumDuration = 0.0;
    for (const auto& r : routes)
        sumDuration += r.duration;
    REQUIRE(std::abs(sumDuration - totalCost) < 1e-9);
}

TEST_CASE("FastCARP on small.dat with --time runs and stays feasible", "[verify_algorithm]") {
    Digraph G;
    int depot = 0;
    double fileCap = 0;
    REQUIRE(loadInstance("tests/fixtures/small.dat", G, depot, fileCap));

    std::vector<int> requiredIndices;
    for (size_t i = 0; i < G.arcs.size(); ++i)
        if (G.arcs[i].required) requiredIndices.push_back(static_cast<int>(i));

    double capacity = 10.0;
    FastCARP fastcarp(capacity, 1.0, 2);
    REQUIRE(fastcarp.run("tests/fixtures/small.dat", 0.5));

    const auto& routes = fastcarp.getBestRoutes();
    std::set<int> covered;
    for (const auto& r : routes) {
        REQUIRE(r.demand <= capacity + 1e-9);
        for (int aIdx : r.arcs) {
            if (static_cast<size_t>(aIdx) < G.arcs.size() && G.arcs[aIdx].required)
                covered.insert(aIdx);
        }
    }
    REQUIRE(covered.size() == requiredIndices.size());
}

TEST_CASE("FastCARP on instances/lavras02.dat produces feasible solution", "[verify_algorithm][lavras02]") {
    Digraph G;
    int depot = 0;
    double fileCap = 0;
    REQUIRE(loadInstance("instances/lavras02.dat", G, depot, fileCap));

    int numRequired = 0;
    double requiredCostSum = 0.0;
    for (size_t i = 0; i < G.arcs.size(); ++i) {
        if (G.arcs[i].required) {
            ++numRequired;
            requiredCostSum += (G.arcs[i].serviceCost > 0 ? G.arcs[i].serviceCost : G.arcs[i].cost);
        }
    }
    REQUIRE(numRequired == 82);

    double capacity = 5400.0;
    FastCARP fastcarp(capacity, 1.0, 5);
    REQUIRE(fastcarp.run("instances/lavras02.dat", 0.0));

    const auto& routes = fastcarp.getBestRoutes();
    double totalCost = fastcarp.getBestCost();

    REQUIRE(!routes.empty());
    REQUIRE(totalCost >= 0.0);
    REQUIRE(totalCost >= requiredCostSum - 1e-9);

    for (const auto& r : routes)
        REQUIRE(r.demand <= capacity + 1e-9);

    double sumDurations = 0.0;
    for (const auto& r : routes) sumDurations += r.duration;
    REQUIRE(std::abs(sumDurations - totalCost) < 1e-9);
}

TEST_CASE("FastCARP validates all lavras instances", "[verify_algorithm][lavras_all]") {
    namespace fs = std::filesystem;
    const fs::path instancesDir = "instances";
    REQUIRE(fs::is_directory(instancesDir));

    for (const auto& entry : fs::directory_iterator(instancesDir)) {
        if (!entry.is_regular_file()) continue;
        const fs::path p = entry.path();
        if (p.extension() != ".dat") continue;
        if (p.filename().string().rfind("lavras", 0) != 0) continue;

        Digraph G;
        int depot = 0;
        double fileCap = 0.0;
        INFO("instance: " << p.string());
        REQUIRE(loadInstance(p.string(), G, depot, fileCap));

        FastCARP fastcarp(fileCap, 1.0, 5);
        REQUIRE(fastcarp.run(p.string(), 0.0));

        const auto& routes = fastcarp.getBestRoutes();
        std::string err;
        const bool ok = validateSolution(routes, fastcarp.getGraph(), fastcarp.getDepot(), &err);
        INFO("validation error: " << err);
        REQUIRE(ok);
    }
}
