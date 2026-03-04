// ======================= FastCARP.cpp =======================
#include "FastCarp.hpp"
#include "InstanceLoader.hpp"
#include "Paste.hpp"
#include <chrono>
#include <algorithm>
#include <cmath>

FastCARP::FastCARP(double vehicleCapacity, double a, int psiVal)
    : W(vehicleCapacity), alpha(a), psi(psiVal),
      bestCost_(1e99),
      optimiser_(psiVal, vehicleCapacity, a),
      cutter_(vehicleCapacity, a) {}

bool FastCARP::run(const std::string& instanceFile, double runtimeLimit) {
    int depot = 0;
    double fileCapacity = 0;
    if (!loadInstance(instanceFile, G, depot, fileCapacity)) {
        return false;
    }

    CreateGiantTour builder(G);
    giantTour = builder.build();
    if (giantTour.arcs.empty()) {
        bestRoutes_.clear();
        bestCost_ = 0.0;
        return true;
    }

    std::vector<double> arcDemand(G.arcs.size(), 0.0);
    for (size_t i = 0; i < G.arcs.size(); ++i)
        arcDemand[i] = G.arcs[i].demand;

    CreateDistricts districtBuilder(giantTour.arcs, arcDemand, W);
    districts = districtBuilder.build();

    computeCurrentSolution(bestRoutes_, bestCost_);

    if (runtimeLimit <= 0.0 || districts.size() < 2) {
        return true;
    }

    auto startTime = std::chrono::steady_clock::now();
    int k1 = 0;
    int k2 = 1;
    const size_t maxIterations = 50000;
    size_t iterations = 0;

    while (iterations < maxIterations) {
        ++iterations;
        auto now = std::chrono::steady_clock::now();
        double elapsed = std::chrono::duration<double>(now - startTime).count();
        if (elapsed >= runtimeLimit) break;

        District merged = MergeDistricts::merge(districts[k1], districts[k2]);
        const int oldStart = merged.start;
        const int oldEnd = merged.end;
        const int oldLen = oldEnd - oldStart + 1;
        if (oldStart < 0 || oldEnd >= static_cast<int>(giantTour.arcs.size()) || oldLen <= 0) break;
        if (static_cast<size_t>(oldLen) > 1000000u) break;

        std::vector<Route> newRoutes = optimiser_.run(giantTour, merged, G, U);

        std::vector<int> newSegment;
        for (const auto& r : newRoutes)
            for (int a : r.arcs)
                newSegment.push_back(a);

        const int newLen = static_cast<int>(newSegment.size());
        if (newLen <= 0 || static_cast<size_t>(newLen) > 1000000u) break;
        if (giantTour.arcs.size() - static_cast<size_t>(oldLen) + static_cast<size_t>(newLen) > 1000000u) break;
        const int delta = newLen - oldLen;

        giantTour.arcs.erase(giantTour.arcs.begin() + oldStart, giantTour.arcs.begin() + oldEnd + 1);
        giantTour.arcs.insert(giantTour.arcs.begin() + oldStart, newSegment.begin(), newSegment.end());

        const int tourSize = static_cast<int>(giantTour.arcs.size());
        auto [d1, d2] = SeparateDistrict::separate(District{ 0, newLen - 1, 0.0 });
        districts[k1] = District{ oldStart + d1.start, oldStart + d1.end, 0.0 };
        districts[k2] = District{ oldStart + d2.start, oldStart + d2.end, 0.0 };
        for (int* p : {&districts[k1].start, &districts[k1].end, &districts[k2].start, &districts[k2].end}) {
            if (*p < 0) *p = 0;
            if (*p >= tourSize) *p = tourSize - 1;
        }

        for (size_t i = 0; i < districts.size(); ++i) {
            if (i != static_cast<size_t>(k1) && i != static_cast<size_t>(k2) && districts[i].start > oldEnd) {
                districts[i].start += delta;
                districts[i].end += delta;
                if (districts[i].start < 0) districts[i].start = 0;
                if (districts[i].end >= tourSize) districts[i].end = tourSize - 1;
                if (districts[i].start > districts[i].end) districts[i].start = districts[i].end;
            }
        }

        std::vector<Route> currentRoutes;
        double currentCost = 0.0;
        computeCurrentSolution(currentRoutes, currentCost);
        if (currentCost < bestCost_) {
            bestCost_ = currentCost;
            bestRoutes_ = std::move(currentRoutes);
        }

        k1 = (k1 + 1) % static_cast<int>(districts.size());
        k2 = (k2 + 1) % static_cast<int>(districts.size());
    }

    return true;
}

void FastCARP::computeCurrentSolution(std::vector<Route>& outRoutes, double& outCost) const {
    outRoutes.clear();
    outCost = 0.0;
    const int tourSize = static_cast<int>(giantTour.arcs.size());
    for (const auto& d : districts) {
        if (d.start < 0 || d.end >= tourSize || d.start > d.end) continue;
        auto routes = cutter_.splitDistrict(giantTour, d, G);
        for (auto& r : routes) {
            outRoutes.push_back(std::move(r));
            outCost += r.duration;
        }
    }
}
