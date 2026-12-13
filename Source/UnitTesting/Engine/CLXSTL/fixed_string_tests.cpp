#include <External/Catch2/catch_amalgamated.hpp>
#include <Engine/CLXSTL/fixed_string.hpp>

using namespace clxstd;

TEST_CASE("fixed_string: construction from string literal", "[fixed_string]")
{
    constexpr fixed_string<10> str("Hello");
    REQUIRE(str.size() == 5);
    REQUIRE(str.capacity() == 10);
    REQUIRE(str.view() == "Hello");
}

TEST_CASE("fixed_string: construction from std::string_view", "[fixed_string]")
{
    constexpr std::string_view sv = "World";
    constexpr fixed_string<10> str = fixed_string<10>::from_string_view(sv);
    REQUIRE(str.size() == 5);
    REQUIRE(str.capacity() == 10);
    REQUIRE(str.view() == "World");
}

TEST_CASE("fixed_string: construction from std::string", "[fixed_string]")
{
    std::string s = "FixedString";
    fixed_string<20> str = fixed_string<20>::from_string(s);
    REQUIRE(str.size() == 11);
    REQUIRE(str.capacity() == 20);
    REQUIRE(str.view() == "FixedString");
}

TEST_CASE("fixed_string: construction from another fixed_string", "[fixed_string]")
{
    constexpr fixed_string<10> str1("CopyMe");
    constexpr fixed_string<10> str2(str1);
    REQUIRE(str2.size() == 6);
    REQUIRE(str2.capacity() == 10);
    REQUIRE(str2.view() == "CopyMe");
}

TEST_CASE("fixed_string: construction from another fixed_string with different capacity", "[fixed_string]")
{
    constexpr fixed_string<10> str1("CopyMe");
    constexpr fixed_string<20> str2(str1);
    REQUIRE(str2.size() == 6);
    REQUIRE(str2.capacity() == 20);
    REQUIRE(str2.view() == "CopyMe");
}

TEST_CASE("fixed_string: construction from another fixed_string with smaller capacity", "[fixed_string]")
{
    constexpr fixed_string<10> str1("CopyMe");
    constexpr fixed_string<5> str2(str1);
    REQUIRE(str2.size() == 5);
    REQUIRE(str2.capacity() == 5);
    REQUIRE(str2.view() == "CopyM");
}

TEST_CASE("fixed_string: iteration")
{
    constexpr fixed_string<10> str("Iterate");
    std::string result;
    for (const auto& ch : str)
    {
        result += ch;
    }
    REQUIRE(result == "Iterate");
}