#include "catch2.hpp"
#include "MergeDistricts.hpp"
#include "Types.hpp"

TEST_CASE("MergeDistricts merges two districts", "[merge_districts]") {
    District d1{ 0, 5, 10.0 };
    District d2{ 6, 12, 15.0 };

    District merged = MergeDistricts::merge(d1, d2);

    REQUIRE(merged.start == 0);
    REQUIRE(merged.end == 12);
    REQUIRE(merged.demand == 25.0);
}
