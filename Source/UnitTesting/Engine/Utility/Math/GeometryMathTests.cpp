#include <External/Catch2/catch_amalgamated.hpp>
#include <functional>
#include <type_traits>
#include "Engine/Math/Angle.hpp"
#include "Engine/Math/GeometryMath.hpp"
#include "Engine/Math/Rotator.hpp"

using namespace CLX;

static_assert(!std::is_invocable_v<std::plus<>, Degreesf, Radiansf>);
static_assert(!std::is_invocable_v<std::multiplies<>, Radiansf, Degreesf>);
static_assert(!std::is_invocable_v<std::multiplies<>, Radiusd, Diameterd>);
static_assert(!std::is_invocable_v<std::negate<>, Radiusd>);

TEST_CASE("Angle arithmetic preserves the unit", "[StrongType]")
{
    constexpr Degreesf a{ 6.f };
    constexpr Degreesf b{ 2.f };
    STATIC_REQUIRE(a > b);
    STATIC_REQUIRE(a != b);
    STATIC_REQUIRE(a + b == Degreesf(8.f));
    STATIC_REQUIRE(a - b == Degreesf(4.f));
    STATIC_REQUIRE(a * b == Degreesf(12.f));
    STATIC_REQUIRE(a / b == Degreesf(3.f));
    STATIC_REQUIRE(a + 2.0 == Degreesf(8.f));
    STATIC_REQUIRE(2.f + a == Degreesf(8.f));
    STATIC_REQUIRE(a - 2.0 == Degreesf(4.f));

    constexpr Radiansf angle{ 4.f };
    STATIC_REQUIRE(-angle == Radiansf(-4.f));
    STATIC_REQUIRE(2.f * angle == Radiansf(8.f));
    STATIC_REQUIRE(angle * 0.5 == Radiansf(2.f));
    STATIC_REQUIRE(angle / 2.0 == Radiansf(2.f));
    STATIC_REQUIRE(NormalizeAngle(Degreesf(370.f)) == Degreesf(10.f));
    STATIC_REQUIRE(NormalizeAngle(Degreesf(-370.f)) == Degreesf(-10.f));
}

TEST_CASE("Compound arithmetic reapplies the strong type checker", "[StrongType]")
{
    using Bounded = clxstd::strong_checked_type<int, Clamper<0, 10>, struct BoundedTag,
        clxstd::st::arithmetic, clxstd::st::arithmetic_scalar>;
    Bounded value{ 6 };
    value += Bounded(7);
    REQUIRE(value.value() == 10);
    value /= 2;
    REQUIRE(value.value() == 5);
    value *= 3;
    REQUIRE(value.value() == 10);
    value -= Bounded(8);
    REQUIRE(value.value() == 2);
}

TEST_CASE("GeometryMath::Equality Operator (Radius)", "[GeometryMath]")
{
    constexpr Radiusd radiusA{ 5.0f };
    constexpr Radiusd radiusB{ 5.0f };
    constexpr Radiusd radiusC{ 3.0f };
    REQUIRE(radiusA == radiusB);
    REQUIRE(radiusA != radiusC);
}

TEST_CASE("GeometryMath::Multiplication Operator (Radius * Scalar)", "[GeometryMath]")
{
    constexpr Radiusd radiusA{ 3.0 };
    constexpr double scalar = 2.0;
    const auto result = radiusA * scalar;
    REQUIRE(result == Radiusd(6.0));
    REQUIRE(scalar * radiusA == result);
    REQUIRE(radiusA + radiusA == result);
}
