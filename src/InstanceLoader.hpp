#pragma once

#include <string>
#include "Digraph.hpp"

// Load CARP instance from .dat format (format.dat and instances/ in repo).
// Fills G (1-based node indices); arcs have cost (traversal), serviceCost, demand, required, oneWay.
// Optional: pass non-null outName / outOptimal / outVehicles to receive metadata.
// outVehicles receives the declared fleet size (#Vehicles) or -1 when absent/invalid.
// Returns true on success; on failure returns false and writes message to stderr.
bool loadInstance(const std::string& filename, Digraph& outG, int& outDepot, double& outCapacity,
                  std::string* outName = nullptr, double* outOptimal = nullptr, int* outVehicles = nullptr);
