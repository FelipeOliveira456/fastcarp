// ======================= Preprocessing.hpp =======================
#pragma once
#include <string>
#include "Digraph.hpp"

class Preprocessing {
public:
    static Digraph loadInstance(const std::string& filename);
};
