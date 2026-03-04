#include "catch2.hpp"
#include "Shorten.hpp"
#include "Types.hpp"
#include "Digraph.hpp"

TEST_CASE("Shorten preserves arc sequence", "[shorten]") {
    Digraph G;
    G.n = 3;
    G.arcs = { {0,1,1,1,true}, {1,2,1,1,true}, {2,0,1,1,true} };
    G.outAdj = { {0}, {1}, {2} };

    GiantTour gt;
    gt.arcs = { 0, 1, 2 };

    Shorten(gt, G);

    REQUIRE(gt.arcs.size() == 3u);
    REQUIRE(gt.arcs[0] == 0);
    REQUIRE(gt.arcs[1] == 1);
    REQUIRE(gt.arcs[2] == 2);
}
