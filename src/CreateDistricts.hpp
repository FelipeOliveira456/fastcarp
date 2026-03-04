// ======================= CreateDistricts.hpp =======================
#pragma once

#include <vector>
#include "Types.hpp"

class CreateDistricts {
public:
    CreateDistricts(const std::vector<int>& giantTour,
                    const std::vector<double>& arcDemand,
                    double vehicleCapacity);

    std::vector<District> build();

private:
    const std::vector<int>& tour;
    const std::vector<double>& demand;
    double W;

    double beta;

    void computeBeta();
    std::vector<District> cutMax();
};

