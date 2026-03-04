#pragma once

#include <vector>

// Shared types for FastCARP (per data-model.md).
// GiantTour = sequence of arc indices covering all required arcs.
// District = contiguous segment [start,end] of giant tour with total demand.
// Route = sequence of arcs served by one vehicle; demand <= capacity; has cost/duration.

struct GiantTour {
    std::vector<int> arcs;
};

struct District {
    int start;
    int end;
    double demand;
};

struct Route {
    std::vector<int> arcs;
    double demand;
    double duration;  // or cost; used for solution cost metric only (capacity = demand)
};
