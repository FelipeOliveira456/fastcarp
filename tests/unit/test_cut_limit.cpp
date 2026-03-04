#include "catch2.hpp"
#include "CutLimit.hpp"
#include "Types.hpp"
#include "Digraph.hpp"

TEST_CASE("CutLimit splits district into routes by demand", "[cut_limit]") {
    Digraph G;
    G.n = 4;
    G.arcs = {
        {1, 2, 5.0, 3.0, true},
        {2, 3, 4.0, 2.0, true},
        {3, 1, 6.0, 4.0, true}
    };
    GiantTour gt;
    gt.arcs = {0, 1, 2};
    District d{0, 2, 9.0};
    double W = 10.0;
    double alpha = 1.0;

    CutLimit cutter(W, alpha);
    std::vector<Route> routes = cutter.splitDistrict(gt, d, G);

    REQUIRE(routes.size() >= 1u);
    for (const auto& r : routes) {
        REQUIRE(r.demand <= W + 1e-9);
    }
}
