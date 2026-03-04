// ======================= Paste.cpp =======================
#include "Paste.hpp"
GiantTour Paste(const std::vector<Route>& routes) {
    GiantTour gt;
    for (const auto& r : routes)
        for (int a : r.arcs)
            gt.arcs.push_back(a);
    return gt;
}
