#include "catch2.hpp"
#include "Paste.hpp"
#include "Types.hpp"

TEST_CASE("Paste concatenates routes into one giant tour", "[paste]") {
    Route r1; r1.arcs = {0, 1}; r1.demand = 2.0; r1.duration = 5.0;
    Route r2; r2.arcs = {2, 3}; r2.demand = 3.0; r2.duration = 4.0;
    std::vector<Route> routes = { r1, r2 };

    GiantTour gt = Paste(routes);

    REQUIRE(gt.arcs.size() == 4u);
    REQUIRE(gt.arcs[0] == 0);
    REQUIRE(gt.arcs[1] == 1);
    REQUIRE(gt.arcs[2] == 2);
    REQUIRE(gt.arcs[3] == 3);
}

TEST_CASE("Paste empty routes gives empty tour", "[paste]") {
    std::vector<Route> routes;
    GiantTour gt = Paste(routes);
    REQUIRE(gt.arcs.empty());
}
