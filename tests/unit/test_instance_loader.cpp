#include "catch2.hpp"
#include "InstanceLoader.hpp"

TEST_CASE("InstanceLoader loads small .dat", "[loader]") {
    Digraph G;
    int depot = 0;
    double capacity = 0;
    bool ok = loadInstance("tests/fixtures/small.dat", G, depot, capacity);

    REQUIRE(ok);
    REQUIRE(depot == 1);
    REQUIRE(capacity == 10.0);
    REQUIRE(G.n >= 3);
    REQUIRE(G.arcs.size() >= 4u);
    int numRequired = 0;
    for (const auto& a : G.arcs) if (a.required) ++numRequired;
    REQUIRE(numRequired == 3);
}

TEST_CASE("InstanceLoader rejects missing file", "[loader]") {
    Digraph G;
    int depot = 0;
    double capacity = 0;
    bool ok = loadInstance("tests/fixtures/nonexistent.dat", G, depot, capacity);
    REQUIRE(!ok);
}
