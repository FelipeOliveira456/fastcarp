#include "catch2.hpp"
#include "Split.hpp"
#include "Types.hpp"
#include "Digraph.hpp"

TEST_CASE("Split splits route by demand capacity", "[split]") {
    Digraph G;
    G.n = 4;
    G.arcs = {
        {0, 1, 2.0, 3.0, 2.0, true, false},
        {1, 2, 2.0, 4.0, 2.0, true, false},
        {2, 3, 2.0, 2.0, 2.0, true, false},
        {3, 0, 2.0, 1.0, 2.0, true, false}
    };
    G.outAdj = { {0}, {1}, {2}, {3} };

    Route r;
    r.arcs = {0, 1, 2, 3};
    r.demand = 10.0;
    r.duration = 8.0;

    Split splitter(5.0);  // capacity 5
    std::vector<Route> out = splitter.splitRoute(r, G);

    REQUIRE(out.size() >= 2u);
    for (const auto& route : out) {
        REQUIRE(route.demand <= 5.0 + 1e-9);
    }
}

TEST_CASE("Split single arc under capacity returns one route", "[split]") {
    Digraph G;
    G.n = 2;
    G.arcs = { {0, 1, 1.0, 2.0, 1.0, true, false} };
    G.outAdj = { {0}, {} };
    Route r;
    r.arcs = {0};
    r.demand = 2.0;
    r.duration = 1.0;

    Split splitter(10.0);
    std::vector<Route> out = splitter.splitRoute(r, G);

    REQUIRE(out.size() == 1u);
    REQUIRE(out[0].arcs.size() == 1u);
    REQUIRE(out[0].demand == 2.0);
}
