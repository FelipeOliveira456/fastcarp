#include "catch2.hpp"
#include "Switch.hpp"
#include "Types.hpp"
#include "Digraph.hpp"
#include <unordered_set>

TEST_CASE("Switch inverts segment between duplicate arc", "[switch]") {
    Digraph G;
    G.n = 4;
    G.arcs = { {0,1,1,1,1,true,false}, {1,2,1,1,1,true,false}, {2,0,1,1,1,true,false}, {0,1,1,1,1,true,false} };
    G.outAdj = { {0,3}, {1}, {2}, {} };

    GiantTour gt;
    gt.arcs = { 0, 1, 2, 0 };  // arc 0 appears at index 0 and 3; segment [1,2] can be inverted
    std::unordered_set<int> U;

    bool ok = Switch(gt, U, G);

    REQUIRE(ok);
    REQUIRE(gt.arcs.size() == 4u);
    REQUIRE(gt.arcs[0] == 0);
    REQUIRE(gt.arcs[1] == 2);  // reversed segment
    REQUIRE(gt.arcs[2] == 1);
    REQUIRE(gt.arcs[3] == 0);
    REQUIRE(U.count(0) == 1u);
}

TEST_CASE("Switch returns false when no duplicate found", "[switch]") {
    Digraph G;
    G.n = 3;
    G.arcs = { {0,1,1,1,true,false}, {1,2,1,1,true,false}, {2,0,1,1,true,false} };
    G.outAdj = { {0}, {1}, {2} };
    GiantTour gt;
    gt.arcs = { 0, 1, 2 };
    std::unordered_set<int> U;

    bool ok = Switch(gt, U, G);

    REQUIRE(!ok);
    REQUIRE(U.empty());
}

TEST_CASE("Switch returns false when segment contains unidirectional arc", "[switch][oneway]") {
    // Arc 0 at index 0 and 2; segment = [1]. Arc 1 is oneWay -> invertible false, no inversion.
    Digraph G;
    G.n = 3;
    G.arcs = { {0,1,1,1,1,true,false}, {1,2,1,1,1,true,true}, {2,0,1,1,1,true,false} };  // arc 1 oneWay
    G.outAdj = { {0}, {1}, {2} };
    GiantTour gt;
    gt.arcs = { 0, 1, 0 };  // duplicate arc 0, segment [1] contains oneWay arc
    std::unordered_set<int> U;

    bool ok = Switch(gt, U, G);

    REQUIRE(!ok);
    REQUIRE(gt.arcs[0] == 0);
    REQUIRE(gt.arcs[1] == 1);
    REQUIRE(gt.arcs[2] == 0);
    REQUIRE(U.empty());
}
