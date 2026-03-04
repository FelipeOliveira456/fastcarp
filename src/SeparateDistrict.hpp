// ======================= SeparateDistrict.hpp =======================
#pragma once
#include "Types.hpp"
#include <utility>

class SeparateDistrict {
public:
    static std::pair<District, District> separate(const District& d);
};

