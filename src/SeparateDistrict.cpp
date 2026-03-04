// ======================= SeparateDistrict.cpp =======================
#include "SeparateDistrict.hpp"

std::pair<District, District> SeparateDistrict::separate(const District& d) {
    int mid = d.start + (d.end - d.start) / 2;
    District d1 { d.start, mid, 0.0 };
    District d2 { mid + 1, d.end, 0.0 };
    return { d1, d2 };
}
