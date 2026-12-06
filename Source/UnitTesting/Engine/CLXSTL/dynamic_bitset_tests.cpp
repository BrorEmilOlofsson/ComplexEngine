#include <External/Catch2/catch_amalgamated.hpp>
#include "Engine/CLXSTL/dynamic_bitset.hpp"
#include <bitset>

using namespace clxstd;

TEST_CASE("dynamic_bitset::Default Constructor")
{
    dynamic_bitset bitset;
    REQUIRE(bitset.size() == 0);
}

TEST_CASE("dynamic_bitset::from_range")
{
    std::vector<bool> vec = { true, false, true };
    dynamic_bitset bitset = dynamic_bitset::from_range(vec);
    REQUIRE(bitset.size() == 3);
}

TEST_CASE("dynamic_bitset::from_size")
{
    dynamic_bitset bitset = dynamic_bitset::from_size(5, true);
    REQUIRE(bitset.size() == 5);
    REQUIRE(bitset.all() == true);
}

TEST_CASE("dynamic_bitset::size")
{
    dynamic_bitset bitset;
    REQUIRE(bitset.size() == 0);
}

TEST_CASE("dynamic_bitset::all")
{
    dynamic_bitset bitset;
    REQUIRE(bitset.all() == true);
}

TEST_CASE("dynamic_bitset::none")
{
    dynamic_bitset bitset;
    REQUIRE(bitset.none() == true);
}

TEST_CASE("dynamic_bitset::any")
{
    dynamic_bitset bitset;
    REQUIRE(bitset.any() == false);
}

TEST_CASE("dynamic_bitset::operator[]")
{
    const dynamic_bitset bitset = dynamic_bitset::from_size(3, true);
    REQUIRE(bitset[0] == true);
    REQUIRE(bitset[1] == true);
    REQUIRE(bitset[2] == true);
}

TEST_CASE("dynamic_bitset::operator==")
{
    const dynamic_bitset bitset1 = dynamic_bitset::from_size(3, true);
    const dynamic_bitset bitset2 = dynamic_bitset::from_size(3, true);
    REQUIRE(bitset1 == bitset2);
}

TEST_CASE("dynamic_bitset::operator== (different sizes)")
{
    dynamic_bitset bitset1 = dynamic_bitset::from_size(3, true);
    dynamic_bitset bitset2 = dynamic_bitset::from_size(4, true);
    REQUIRE(bitset1 != bitset2);
}

TEST_CASE("dynamic_bitset::operator== (different values)")
{
    const dynamic_bitset bitset1 = dynamic_bitset::from_size(3, true);
    const dynamic_bitset bitset2 = dynamic_bitset::from_size(3, false);
    REQUIRE(bitset1 != bitset2);
}

TEST_CASE("dynamic_bitset::operator!=")
{
    const dynamic_bitset bitset1 = dynamic_bitset::from_size(3, true);
    const dynamic_bitset bitset2 = dynamic_bitset::from_size(3, false);
    REQUIRE(bitset1 != bitset2);
}

TEST_CASE("dynamic_bitset::operator!= (different sizes)")
{
    const dynamic_bitset bitset1 = dynamic_bitset::from_size(3, true);
    const dynamic_bitset bitset2 = dynamic_bitset::from_size(4, true);
    REQUIRE(bitset1 != bitset2);
}

TEST_CASE("dynamic_bitset::operator!= (different values)")
{
    const dynamic_bitset bitset1 = dynamic_bitset::from_size(3, true);
    const dynamic_bitset bitset2 = dynamic_bitset::from_size(3, false);
    REQUIRE(bitset1 != bitset2);
}

TEST_CASE("dynamic_bitset::operator&=")
{
    dynamic_bitset bitset1 = dynamic_bitset::from_range(std::vector{ true, false, true, false });
    const dynamic_bitset bitset2 = dynamic_bitset::from_range(std::vector{ true, true, false, false });
    bitset1 &= bitset2;
    const dynamic_bitset expected = dynamic_bitset::from_range(std::vector{ true, false, false, false });
    REQUIRE(bitset1 == expected);
}

TEST_CASE("dynamic_bitset::operator|=")
{
    dynamic_bitset bitset1 = dynamic_bitset::from_range(std::vector{ true, false, true, false });
    const dynamic_bitset bitset2 = dynamic_bitset::from_range(std::vector{ true, true, false, false });
    bitset1 |= bitset2;
    const  dynamic_bitset expected = dynamic_bitset::from_range(std::vector{ true, true, true, false });
    REQUIRE(bitset1 == expected);
}

TEST_CASE("dynamic_bitset::operator^=")
{
    dynamic_bitset bitset1 = dynamic_bitset::from_range(std::vector{ true, false, true, false });
    const dynamic_bitset bitset2 = dynamic_bitset::from_range(std::vector{ true, true, false, false });
    bitset1 ^= bitset2;
    const dynamic_bitset expected = dynamic_bitset::from_range(std::vector{ false, true, true, false });
    REQUIRE(bitset1 == expected);
}

TEST_CASE("dynamic_bitset::operator&")
{
    const dynamic_bitset bitset1 = dynamic_bitset::from_range(std::vector{ true, true, false, false });
    const dynamic_bitset bitset2 = dynamic_bitset::from_range(std::vector{ true, false, true, false });
    const dynamic_bitset bitset3 = bitset1 & bitset2;
    const dynamic_bitset expected = dynamic_bitset::from_range(std::vector{ true, false, false, false });
    REQUIRE(bitset3 == expected);
}

TEST_CASE("dynamic_bitset::operator|")
{
    const dynamic_bitset bitset1 = dynamic_bitset::from_range(std::vector{ true, true, false, false });
    const dynamic_bitset bitset2 = dynamic_bitset::from_range(std::vector{ true, false, true, false });
    const dynamic_bitset bitset3 = bitset1 | bitset2;
    const dynamic_bitset expected = dynamic_bitset::from_range(std::vector{ true, true, true, false });
    REQUIRE(bitset3 == expected);
}

TEST_CASE("dynamic_bitset::operator^")
{
    const dynamic_bitset bitset1 = dynamic_bitset::from_range(std::vector{ true, true, false, false });
    const dynamic_bitset bitset2 = dynamic_bitset::from_range(std::vector{ true, false, true, false });
    const dynamic_bitset bitset3 = bitset1 ^ bitset2;
    const dynamic_bitset expected = dynamic_bitset::from_range(std::vector{ false, true, true, false });
    REQUIRE(bitset3 == expected);
}

TEST_CASE("dynamic_bitset::operator~")
{
    const dynamic_bitset bitset = dynamic_bitset::from_range(std::vector{ true, false, true });
    const dynamic_bitset bitset2 = ~bitset;
    const dynamic_bitset expected = dynamic_bitset::from_range(std::vector{ false, true, false });
    REQUIRE(bitset2 == expected);
}