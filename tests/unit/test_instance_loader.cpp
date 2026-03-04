#include "catch2.hpp"
#include "InstanceLoader.hpp"

TEST_CASE("InstanceLoader loads small BEN", "[loader]") {
    Digraph G;
    int depot = 0;
    double capacity = 0;
    bool ok = loadInstance("tests/fixtures/small.ben", G, depot, capacity);

    REQUIRE(ok);
    REQUIRE(depot == 1);
    REQUIRE(capacity == 10.0);
    REQUIRE(G.arcs.size() >= 3u);
}

TEST_CASE("InstanceLoader sets oneWay for arcs with U suffix", "[loader][oneway]") {
    Digraph G;
    int depot = 0;
    double capacity = 0;
    bool ok = loadInstance("tests/fixtures/small_oneway.ben", G, depot, capacity);

    REQUIRE(ok);
    REQUIRE(G.arcs.size() >= 3u);
    REQUIRE(G.arcs[0].oneWay == true);   // first arc ( 1 , 2 ) 5 3 U
    REQUIRE(G.arcs[1].oneWay == false);
    REQUIRE(G.arcs[2].oneWay == false);
}
