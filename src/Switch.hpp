// ======================= Switch.hpp =======================
#pragma once
#include <unordered_set>
#include "Types.hpp"
#include "Digraph.hpp"
bool Switch(GiantTour& gt,
            std::unordered_set<int>& U,
            const Digraph& G);
