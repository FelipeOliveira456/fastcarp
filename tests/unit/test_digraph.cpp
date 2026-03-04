#define CATCH_CONFIG_MAIN
#include "catch2.hpp"
#include "Digraph.hpp"

TEST_CASE("Digraph build and outAdj", "[digraph]") {
    Digraph G;
    G.n = 3;
    G.arcs = {
        {0, 1, 1.0, 1.0, true},
        {1, 2, 1.0, 1.0, true},
        {2, 0, 1.0, 1.0, true}
    };
    G.outAdj.resize(3);
    G.outAdj[0].push_back(0);
    G.outAdj[1].push_back(1);
    G.outAdj[2].push_back(2);

    REQUIRE(G.arcs.size() == 3u);
    REQUIRE(G.outAdj[0].size() == 1u);
    REQUIRE(G.arcs[G.outAdj[0][0]].to == 1);
}
