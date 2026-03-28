#pragma once

#include "Types.hpp"
#include "Digraph.hpp"
#include <vector>
#include <ostream>
#include <string>

// Convert a route (arc indices) to steps (node_from, node_to, S-T) for results/ output.
std::vector<RouteStep> routeToSteps(const Route& r, const Digraph& G);

// Check routes: each starts and ends at depot; each step (node_from, node_to) exists in G.
bool isRouteFeasible(const std::vector<Route>& routes, const Digraph& G, int depot);

// Validate route sequence and required coverage:
// - every route starts/ends at depot and is contiguous
// - every required arc is traversed at least once
// - no arc index is out of bounds
// When errorOut is provided, it receives a readable failure reason.
bool validateSolution(const std::vector<Route>& routes, const Digraph& G, int depot, std::string* errorOut = nullptr);

// Number of depot-to-depot feasible walks after route expansion/splitting.
size_t expandedRouteCount(const std::vector<Route>& routes, const Digraph& G, int depot);

// Write routes as tuple lines.
// Each route is expanded to a feasible walk:
// depot -> shortest path to first task -> task arc -> ... -> shortest path back to depot.
// Output format: one line per route as "(u, v, T/S), ...".
// Required arcs are marked as service (S) only the first time they are traversed
// in the whole solution; subsequent traversals of the same required arc are marked T.
void writeRoutesToStream(std::ostream& out, const std::vector<Route>& routes, const Digraph& G, int depot);
