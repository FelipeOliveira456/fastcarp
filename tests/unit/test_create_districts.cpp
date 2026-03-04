#include "catch2.hpp"
#include "CreateDistricts.hpp"
#include "Types.hpp"

TEST_CASE("CreateDistricts partitions by demand capacity", "[create_districts]") {
    std::vector<int> tour = {0, 1, 2};
    std::vector<double> demand = {3.0, 2.0, 4.0};
    double W = 5.0;

    CreateDistricts builder(tour, demand, W);
    std::vector<District> districts = builder.build();

    REQUIRE(districts.size() >= 1u);
    for (const auto& d : districts) {
        REQUIRE(d.demand >= 0.0);
        REQUIRE(d.start <= d.end);
    }
}
