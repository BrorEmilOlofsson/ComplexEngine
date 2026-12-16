#include <External/Catch2/catch_amalgamated.hpp>
#include "Engine/CLXSTL/string_utility.hpp"

using namespace clxstd;

TEST_CASE("clxstd::to_wstring", "[string_utility]")
{
    SECTION("Converts std::string to std::wstring")
    {
        std::string str = "Hello, World!";
        std::wstring expected = L"Hello, World!";
        REQUIRE(to_wstring(str) == expected);
    }
    SECTION("Converts std::string_view to std::wstring")
    {
        std::string_view strView = "Hello, World!";
        std::wstring expected = L"Hello, World!";
        REQUIRE(to_wstring(strView) == expected);
    }
    SECTION("Converts const char* to std::wstring")
    {
        const char* cStr = "Hello, World!";
        std::wstring expected = L"Hello, World!";
        REQUIRE(to_wstring(cStr) == expected);
    }
}

TEST_CASE("clxstd::to_lower", "[string_utility]")
{
    std::string str = "Hello, World!";
    std::string expected = "hello, world!";
    REQUIRE(to_lower(str) == expected);
}

TEST_CASE("clxstd::to_upper", "[string_utility]")
{
    std::string str = "Hello, World!";
    std::string expected = "HELLO, WORLD!";
    REQUIRE(to_upper(str) == expected);
}