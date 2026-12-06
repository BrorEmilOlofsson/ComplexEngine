#include <External/Catch2/catch_amalgamated.hpp>
#include "Engine/CLXSTL/sparse_map.hpp"

using namespace clxstd;

TEST_CASE("sparse_map::add and sparse_map::contains")
{
    sparse_map<int> ints;
    REQUIRE(ints.size() == 0);
    REQUIRE(ints.empty());
    ints.insert(10, 42);
    REQUIRE(ints.size() == 1);
    REQUIRE(!ints.empty());
    REQUIRE(ints.contains(10));
    REQUIRE(!ints.contains(5));
    ints.insert(5, 100);
    REQUIRE(ints.size() == 2);
    REQUIRE(ints.contains(10));
    REQUIRE(ints.contains(5));
    ints.erase(10);
    REQUIRE(ints.size() == 1);
    REQUIRE(!ints.contains(10));
    REQUIRE(ints.contains(5));
    ints.erase(5);
    REQUIRE(ints.size() == 0);
    REQUIRE(!ints.contains(10));
    REQUIRE(!ints.contains(5));
}

TEST_CASE("sparse_map::find")
{
    sparse_map<int> ints;
    ints.insert(10, 42);
    ints.insert(5, 100);
    auto [it1, found1] = ints.find(10);
    REQUIRE(found1);
    REQUIRE(it1 != ints.end());
    REQUIRE((*it1).first == 10);
    REQUIRE((*it1).second == 42);
    auto [it2, found2] = ints.find(5);
    REQUIRE(found2);
    REQUIRE(it2 != ints.end());
    REQUIRE((*it2).first == 5);
    REQUIRE((*it2).second == 100);
    auto [it3, found3] = ints.find(20);
    REQUIRE(!found3);
    REQUIRE(it3 == ints.end());
}

TEST_CASE("sparse_map::lookup")
{
    sparse_map<int> ints;
    ints.insert(10, 42);
    ints.insert(5, 100);
    auto value1 = ints.lookup(10);
    REQUIRE(value1.has_value());
    REQUIRE(*value1 == 42);
    auto value2 = ints.lookup(5);
    REQUIRE(value2.has_value());
    REQUIRE(*value2 == 100);
    auto value3 = ints.lookup(20);
    REQUIRE(!value3.has_value());

    std::map<int, int> ints2;
}