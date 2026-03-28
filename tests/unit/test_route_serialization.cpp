#include "catch2.hpp"
#include "RouteSerialization.hpp"
#include "Types.hpp"
#include "Digraph.hpp"
#include <sstream>

TEST_CASE("routeToSteps converts arc indices to node steps with S/T", "[route_serialization]") {
    Digraph G;
    G.n = 3;
    G.arcs = {
        {0, 1, 1.0, 1.0, 1.0, true, false},
        {1, 2, 1.0, 1.0, 1.0, true, false},
        {2, 0, 1.0, 1.0, 1.0, true, false}
    };

    Route r;
    r.arcs = {0, 1, 2};
    auto steps = routeToSteps(r, G);
    REQUIRE(steps.size() == 3u);
    REQUIRE(steps[0].node_from == 0);
    REQUIRE(steps[0].node_to == 1);
    REQUIRE(steps[0].is_service == true);
    REQUIRE(steps[1].node_from == 1);
    REQUIRE(steps[1].node_to == 2);
    REQUIRE(steps[1].is_service == true);
    REQUIRE(steps[2].node_from == 2);
    REQUIRE(steps[2].node_to == 0);
    REQUIRE(steps[2].is_service == true);
}

TEST_CASE("routeToSteps marks repeated required arc as traversal on second visit", "[route_serialization]") {
    Digraph G;
    G.n = 2;
    G.arcs = {
        {0, 1, 1.0, 1.0, 2.0, true, false},
        {1, 0, 1.0, 0.0, 0.0, false, false}
    };

    Route r;
    r.arcs = {0, 1, 0};
    auto steps = routeToSteps(r, G);
    REQUIRE(steps.size() == 3u);
    REQUIRE(steps[0].is_service == true);
    REQUIRE(steps[1].is_service == false);
    REQUIRE(steps[2].is_service == false);
}

TEST_CASE("isRouteFeasible accepts depot-start/end connected routes", "[route_serialization]") {
    Digraph G;
    G.n = 3;
    G.arcs = {
        {0, 1, 1.0, 1.0, 1.0, true, false},
        {1, 0, 1.0, 0.0, 0.0, false, false}
    };
    std::vector<Route> routes = { { {0, 1}, 1.0, 2.0 } };
    REQUIRE(isRouteFeasible(routes, G, 0) == true);
}

TEST_CASE("isRouteFeasible rejects route unreachable from depot", "[route_serialization]") {
    Digraph G;
    G.n = 3;
    G.arcs = {
        {1, 0, 1.0, 1.0, 1.0, true, false}
    };
    std::vector<Route> routes = { { {0}, 0.0, 1.0 } };  // task starts at 1; no path 0->1
    REQUIRE(isRouteFeasible(routes, G, 0) == false);
}

TEST_CASE("isRouteFeasible rejects route not ending at depot", "[route_serialization]") {
    Digraph G;
    G.n = 3;
    G.arcs = {
        {0, 1, 1.0, 1.0, 1.0, true, false},
        {1, 2, 1.0, 1.0, 1.0, true, false}
    };
    std::vector<Route> routes = { { {0, 1}, 1.0, 1.0 } };  // ends at 1, not depot 0
    REQUIRE(isRouteFeasible(routes, G, 0) == false);
}

TEST_CASE("validateSolution requires all required arcs to be covered", "[route_serialization]") {
    Digraph G;
    G.n = 3;
    G.arcs = {
        {0, 1, 1.0, 1.0, 1.0, true, false},
        {1, 0, 1.0, 0.0, 0.0, false, false},
        {0, 2, 1.0, 1.0, 1.0, true, true},
        {2, 0, 1.0, 0.0, 0.0, false, true}
    };
    std::vector<Route> incomplete = { { {0, 1}, 1.0, 2.0 } };
    std::vector<Route> complete = { { {0, 1, 2, 3}, 2.0, 4.0 } };

    std::string err;
    REQUIRE(validateSolution(incomplete, G, 0, &err) == false);
    REQUIRE(!err.empty());
    REQUIRE(validateSolution(complete, G, 0, &err) == true);
}

TEST_CASE("writeRoutesToStream uses tuple format and global first-service rule", "[route_serialization]") {
    Digraph G;
    G.n = 2;
    G.arcs = {
        {1, 2, 2.0, 1.0, 3.0, true, false},
        {2, 1, 2.0, 0.0, 0.0, false, false}
    };
    std::vector<Route> routes = {
        { {0, 1}, 1.0, 4.0 },
        { {0, 1}, 1.0, 4.0 }
    };

    std::ostringstream out;
    writeRoutesToStream(out, routes, G, 1);
    const std::string text = out.str();
    REQUIRE(text.find("(1, 2, S), (2, 1, T)") != std::string::npos);
    REQUIRE(text.find("(1, 2, T), (2, 1, T)") != std::string::npos);
}
