// ======================= OptimiseDistricts.cpp =======================
#include "OptimiseDistricts.hpp"

OptimiseDistricts::OptimiseDistricts(int psi, double capacity, double a)
    : iterations(psi), W(capacity), alpha(a), cutter(capacity, a), splitter(capacity) {}

std::vector<Route> OptimiseDistricts::run(GiantTour& gt, const District& district, const Digraph& G, std::unordered_set<int>& U) {
    // Work on the district segment only (copy)
    GiantTour segmentGT;
    segmentGT.arcs.assign(gt.arcs.begin() + district.start, gt.arcs.begin() + district.end + 1);
    District segD{ 0, static_cast<int>(segmentGT.arcs.size()) - 1, 0.0 };

    const size_t maxSegmentSize = 50000;
    if (segmentGT.arcs.size() > maxSegmentSize) return cutter.splitDistrict(segmentGT, segD, G);

    std::vector<Route> routes = cutter.splitDistrict(segmentGT, segD, G);

    for (int i = 0; i < iterations; ++i) {
        segmentGT = Paste(routes);
        if (segmentGT.arcs.size() > maxSegmentSize) break;
        Switch(segmentGT, U, G);
        Shorten(segmentGT, G);

        // Single route from full segment, then split by capacity
        Route fullRoute;
        fullRoute.arcs = segmentGT.arcs;
        fullRoute.demand = 0;
        fullRoute.duration = 0;
        for (int aIdx : fullRoute.arcs) {
            const Arc& a = G.arcs[aIdx];
            if (a.required) fullRoute.demand += a.demand;
            fullRoute.duration += (a.serviceCost > 0 ? a.serviceCost : a.cost);
        }
        routes = splitter.splitRoute(fullRoute, G);

        for (auto& r : routes) {
            GiantTour tempGt;
            tempGt.arcs = r.arcs;
            Shorten(tempGt, G);
            r.arcs = tempGt.arcs;
        }
    }

    return routes;
}
