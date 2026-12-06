#include <External/Catch2/catch_amalgamated.hpp>
#include "Engine/CLXSTL/byte_offset.hpp"

using namespace clxstd;

TEST_CASE("byte_offset get_byte_offset", "[byte_offset]")
{
    struct TestStruct
    {
        int a;
        float b;
        char c;
    };
    byte_offset offsetA = get_byte_offset(&TestStruct::a);
    byte_offset offsetB = get_byte_offset(&TestStruct::b);
    byte_offset offsetC = get_byte_offset(&TestStruct::c);
    REQUIRE(offsetA.value == 0);
    REQUIRE(offsetB.value == sizeof(int));
    REQUIRE(offsetC.value == sizeof(int) + sizeof(float));
}

TEST_CASE("byte_offset arithmetic", "[byte_offset]")
{
    byte_offset offset1{ 10 };
    byte_offset offset2{ 5 };
    SECTION("Addition")
    {
        byte_offset result = offset1 + offset2;
        REQUIRE(result.value == 15);
    }
    SECTION("Subtraction")
    {
        byte_offset result = offset1 - offset2;
        REQUIRE(result.value == 5);
    }
    SECTION("Compound Addition")
    {
        offset1 += offset2;
        REQUIRE(offset1.value == 15);
    }
    SECTION("Compound Subtraction")
    {
        offset1 -= offset2;
        REQUIRE(offset1.value == 5);
    }
}

TEST_CASE("byte_offset pointer arithmetic", "[byte_offset]")
{
    int arr[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    int* ptr = arr;
    byte_offset offset{ sizeof(int) * 3 }; // Offset to the fourth element
    int* newPtr = ptr + offset;
    REQUIRE(*newPtr == 3);
}