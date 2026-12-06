#include <External/Catch2/catch_amalgamated.hpp>
#include "Engine/CLXSTL/enum_utility.hpp"

using namespace clxstd;

enum class TestEnum : uint32_t
{
    Value1 = 0,
    Value2 = 1,
    Value3 = 2,
};

std::string_view ToString(TestEnum value)
{
    switch (value)
    {
    case TestEnum::Value1:
        return "Value1";
    case TestEnum::Value2:
        return "Value2";
    case TestEnum::Value3:
        return "Value3";
    default:
        return "Unknown";
    }
}

enum class TestBitMaskEnum : uint32_t
{
    None = 0,
    Value1 = 1 << 0,
    Value2 = 1 << 1,
    Value3 = 1 << 2,
};

template<>
struct clxstd::enum_count<TestEnum> : std::integral_constant<std::size_t, 3> {};

template<>
struct clxstd::is_enum_bitfield<TestBitMaskEnum> : std::true_type {};

TEST_CASE("Enum operator| and operator& tests", "[enum_utility]")
{
    TestBitMaskEnum value1 = TestBitMaskEnum::Value1;
    TestBitMaskEnum value2 = TestBitMaskEnum::Value2;
    auto combined = value1 | value2;
    REQUIRE(std::to_underlying(combined) == (std::to_underlying(value1) | std::to_underlying(value2)));
    auto intersected = combined & value1;
    REQUIRE(std::to_underlying(intersected) == std::to_underlying(value1));
}

TEST_CASE("Enum utility tests", "[enum_utility]")
{
    SECTION("Enum view test")
    {
        static_assert(enum_count<TestEnum>::value == 3, "Enum count should be 3");
        const std::vector<TestEnum> enumValues = enum_view<TestEnum>() | std::views::transform([](const auto& enumValue) { return enumValue.value; }) | std::ranges::to<std::vector>();
        REQUIRE(enumValues == std::vector{ TestEnum::Value1, TestEnum::Value2, TestEnum::Value3 });
        const std::vector<std::string_view> strings = enumValues | std::views::transform([](const auto& enumValue) { return ToString(enumValue); }) | std::ranges::to<std::vector>();
        REQUIRE(strings == std::vector<std::string_view>{ ToString(TestEnum::Value1), ToString(TestEnum::Value2), ToString(TestEnum::Value3) });
    }
}