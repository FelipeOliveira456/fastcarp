// ======================= Switch.cpp =======================
#include "Switch.hpp"
#include <algorithm>

// Inversion disallowed when segment contains a unidirectional arc (per spec FR-002, FR-003).
static bool invertible(const std::vector<int>& seg,
                       const Digraph& G) {
    for (int a : seg) {
        if (a < 0 || a >= (int)G.arcs.size()) return false;
        if (G.arcs[a].oneWay) return false;
    }
    return true;
}

bool Switch(GiantTour& gt,
            std::unordered_set<int>& U,
            const Digraph& G) {
    for (size_t i = 0; i < gt.arcs.size(); ++i) {
        int v = gt.arcs[i];
        if (U.count(v)) continue;
        for (size_t j = i + 1; j < gt.arcs.size(); ++j) {
            if (gt.arcs[j] != v) continue;
            std::vector<int> seg(gt.arcs.begin() + i + 1,
                                 gt.arcs.begin() + j);
            if (!invertible(seg, G)) continue;
            std::reverse(seg.begin(), seg.end());
            std::copy(seg.begin(), seg.end(), gt.arcs.begin() + i + 1);
            U.insert(v);
            return true;
        }
    }
    U.clear();
    return false;
}
