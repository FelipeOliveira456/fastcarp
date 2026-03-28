// ======================= CutLimit.cpp =======================
#include "CutLimit.hpp"

CutLimit::CutLimit(double capacity, double a) : W(capacity), alpha(a) {}

std::vector<Route> CutLimit::splitDistrict(const GiantTour& gt,
                                           const District& district,
                                           const Digraph& G) const {
    std::vector<Route> routes;
    int start = district.start;
    double acc = 0.0;
    
    for (int i = district.start; i <= district.end; ++i) {
        const Arc& arc = G.arcs[gt.arcs[i]];
        if (arc.required) acc += arc.demand;

        if (acc > W) {
            int cut = i - 1;
            double safetyDemand = 0.0;
            int safety = start;
            for (int j = start; j <= cut; ++j) {
                const Arc& a = G.arcs[gt.arcs[j]];
                if (a.required) safetyDemand += a.demand;
                if (safetyDemand <= alpha * W) safety = j;
            }
            Route r;
            r.arcs.assign(gt.arcs.begin() + start, gt.arcs.begin() + safety + 1);
            r.demand = safetyDemand;
            double costSum = 0.0;
            for (int j = start; j <= safety; ++j) {
                const Arc& a = G.arcs[gt.arcs[j]];
                costSum += (a.serviceCost > 0 ? a.serviceCost : a.cost);
            }
            r.duration = costSum;
            routes.push_back(r);

            start = safety + 1;
            acc = 0.0;
            i = start - 1;
        }
    }

    if (start <= district.end) {
        Route r;
        r.arcs.assign(gt.arcs.begin() + start, gt.arcs.begin() + district.end + 1);
        double d = 0.0;
        double costSum = 0.0;
        for (int i = start; i <= district.end; ++i) {
            const Arc& a = G.arcs[gt.arcs[i]];
            if (a.required) d += a.demand;
            costSum += (a.serviceCost > 0 ? a.serviceCost : a.cost);
        }
        r.demand = d;
        r.duration = costSum;
        routes.push_back(r);
    }

    return routes;
}
