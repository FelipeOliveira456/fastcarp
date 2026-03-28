#include "catch2.hpp"
#include "CreateGiantTour.hpp"
#include "Digraph.hpp"

TEST_CASE("CreateGiantTour builds eulerian tour on small graph", "[create_giant_tour]") {
    Digraph G;
    G.n = 4;
    G.arcs = {
        {1, 2, 1.0, 1.0, 0.0, true, false},
        {2, 3, 1.0, 1.0, 0.0, true, false},
        {3, 1, 1.0, 1.0, 0.0, true, false}
    };
    G.outAdj.resize(5);
    G.outAdj[1].push_back(0);
    G.outAdj[2].push_back(1);
    G.outAdj[3].push_back(2);

    CreateGiantTour builder(G);
    GiantTour gt = builder.build();

    REQUIRE(gt.arcs.size() == 3u);
}

TEST_CASE("CreateGiantTour ignores isolated non-required nodes as components", "[create_giant_tour]") {
    Digraph G;
    G.n = 1000;  // many isolated nodes
    G.arcs = {
        {1, 2, 1.0, 1.0, 0.0, true, false},
        {2, 3, 1.0, 1.0, 0.0, true, false},
        {3, 1, 1.0, 1.0, 0.0, true, false}
    };
    G.outAdj.resize(G.n + 1);
    G.outAdj[1].push_back(0);
    G.outAdj[2].push_back(1);
    G.outAdj[3].push_back(2);

    CreateGiantTour builder(G);
    GiantTour gt = builder.build();

    REQUIRE(gt.arcs.size() == 3u);
}
