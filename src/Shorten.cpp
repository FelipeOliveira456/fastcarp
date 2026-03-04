// ======================= Shorten.cpp =======================
#include "Shorten.hpp"
void Shorten(GiantTour& gt, const Digraph& G) {
    std::vector<int> out;
    for (size_t i = 0; i < gt.arcs.size(); ++i)
        out.push_back(gt.arcs[i]);
    gt.arcs.swap(out);
}
