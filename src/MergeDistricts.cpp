// ======================= MergeDistricts.cpp =======================
#include "MergeDistricts.hpp"

District MergeDistricts::merge(const District& d1, const District& d2) {
    District d;
    d.start = d1.start;
    d.end = d2.end;
    d.demand = d1.demand + d2.demand;
    return d;
}
