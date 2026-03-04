// ======================= CreateDistricts.cpp =======================
#include "CreateDistricts.hpp"
#include <cmath>

CreateDistricts::CreateDistricts(const std::vector<int>& giantTour,
                                 const std::vector<double>& arcDemand,
                                 double vehicleCapacity)
    : tour(giantTour), demand(arcDemand), W(vehicleCapacity) {
}

std::vector<District> CreateDistricts::build() {
    computeBeta();
    auto districts = cutMax();

    if (districts.size() >= 2 && districts.back().demand <= 1.1 * W) {
        districts[districts.size() - 2].end = districts.back().end;
        districts[districts.size() - 2].demand += districts.back().demand;
        districts.pop_back();
    }

    return districts;
}

void CreateDistricts::computeBeta() {
    double totalDemand = 0.0;
    for (int arc : tour)
        totalDemand += demand[arc];

    double K = std::ceil(totalDemand / W);
    beta = std::ceil(std::sqrt(K));
}

std::vector<District> CreateDistricts::cutMax() {
    std::vector<District> districts;

    int start = 0;
    double acc = 0.0;

    for (int i = 0; i < (int)tour.size(); ++i) {
        acc += demand[tour[i]];
        if (acc >= beta * W) {
            districts.push_back({start, i, acc});
            start = i + 1;
            acc = 0.0;
        }
    }

    if (start < (int)tour.size())
        districts.push_back({start, (int)tour.size() - 1, acc});

    return districts;
}
