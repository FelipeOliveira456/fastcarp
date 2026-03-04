#pragma once

#include <string>
#include "Digraph.hpp"

// Load CARP instance from BEN/CARPLIB format (research.md, CARPLIB READ_ME).
// Fills G (1-based node indices from file; arcs get from, to, cost, demand, required).
// Returns true on success; on failure returns false and writes message to stderr.
bool loadInstance(const std::string& filename, Digraph& outG, int& outDepot, double& outCapacity);
