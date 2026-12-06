#pragma once
#include <External/Catch2/catch_amalgamated.hpp>
#include "Engine/CLXSTL/indirect.hpp"

using namespace clxstd;

TEST_CASE("indirect::default constructor")
{
    indirect<int> indirectInt;
    REQUIRE(*indirectInt == 0);
}

TEST_CASE("indirect::constructor with arguments")
{
    indirect<int> indirectInt(42);
    REQUIRE(!indirectInt.valueless_after_move());
    REQUIRE(*indirectInt == 42);
}

TEST_CASE("indirect::copy constructor")
{
    indirect<int> indirectInt1(42);
    indirect<int> indirectInt2(indirectInt1);
    REQUIRE(!indirectInt2.valueless_after_move());
    REQUIRE(*indirectInt2 == 42);
    REQUIRE(&(*indirectInt1) != &(*indirectInt2));
}

TEST_CASE("indirect::move constructor")
{
    indirect<int> indirectInt1(42);
    indirect<int> indirectInt2(std::move(indirectInt1));
    REQUIRE(!indirectInt2.valueless_after_move());
    REQUIRE(*indirectInt2 == 42);
    REQUIRE(indirectInt1.valueless_after_move());
}

TEST_CASE("indirect::copy assignment operator")
{
    indirect<int> indirectInt1(42);
    indirect<int> indirectInt2;
    indirectInt2 = indirectInt1;
    REQUIRE(!indirectInt2.valueless_after_move());
    REQUIRE(*indirectInt2 == 42);
    REQUIRE(&(*indirectInt1) != &(*indirectInt2));
}

TEST_CASE("indirect::move assignment operator")
{
    indirect<int> indirectInt1(42);
    indirect<int> indirectInt2;
    indirectInt2 = std::move(indirectInt1);
    REQUIRE(!indirectInt2.valueless_after_move());
    REQUIRE(*indirectInt2 == 42);
    REQUIRE(indirectInt1.valueless_after_move());
}

TEST_CASE("indirect::operator* and operator->")
{
    indirect<std::string> indirectString(std::string("Hello, World!"));
    REQUIRE(!indirectString.valueless_after_move());
    REQUIRE(*indirectString == "Hello, World!");
    REQUIRE(indirectString->size() == 13);
}

TEST_CASE("indirect::swap")
{
    indirect<int> indirectInt1(42);
    indirect<int> indirectInt2(100);
    indirectInt1.swap(indirectInt2);
    REQUIRE(*indirectInt1 == 100);
    REQUIRE(*indirectInt2 == 42);
}