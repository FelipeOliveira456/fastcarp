// ======================= Split.cpp =======================
#include "Split.hpp"

Split::Split(double capacity) : W(capacity) {}

std::vector<Route> Split::splitRoute(const Route& route, const Digraph& G) {
    std::vector<Route> result;
    Route cur;
    cur.demand = 0;
    cur.duration = 0;

    for (int aIdx : route.arcs) {
        const Arc& a = G.arcs[aIdx];
        if (a.required && cur.demand + a.demand > W) {
            result.push_back(cur);
            cur = Route();
            cur.demand = 0;
            cur.duration = 0;
        }
        cur.arcs.push_back(aIdx);
        if (a.required) cur.demand += a.demand;
        cur.duration += (a.serviceCost > 0 ? a.serviceCost : a.cost);
    }

    if (!cur.arcs.empty()) result.push_back(cur);
    return result;
}
