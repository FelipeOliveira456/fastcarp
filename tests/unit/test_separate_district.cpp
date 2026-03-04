#include "catch2.hpp"
#include "SeparateDistrict.hpp"
#include "Types.hpp"

TEST_CASE("SeparateDistrict splits district in two", "[separate_district]") {
    District d{ 0, 10, 0.0 };

    auto [d1, d2] = SeparateDistrict::separate(d);

    REQUIRE(d1.start == 0);
    REQUIRE(d1.end == 5);   // mid = 0 + (10-0)/2 = 5
    REQUIRE(d2.start == 6);
    REQUIRE(d2.end == 10);
}

TEST_CASE("SeparateDistrict two-element district", "[separate_district]") {
    District d{ 0, 1, 0.0 };
    auto [d1, d2] = SeparateDistrict::separate(d);
    REQUIRE(d1.start == 0);
    REQUIRE(d1.end == 0);
    REQUIRE(d2.start == 1);
    REQUIRE(d2.end == 1);
}
