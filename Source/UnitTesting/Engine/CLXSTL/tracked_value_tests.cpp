#include <External/Catch2/catch_amalgamated.hpp>
#include "Engine/CLXSTL/tracked_value.hpp"
#include "Engine/Utility/PrintStruct.hpp"
#include <memory>

using namespace CLX;
using namespace clxstd;

TEST_CASE("tracked_value default constructor", "[beehive]")
{
    tracked_value<int> i;

    REQUIRE((*i) == 0);
    REQUIRE(i.valueless_after_move() == false);
}

TEST_CASE("tracked_value copy constructor", "[beehive]")
{
    auto counter = CounterStruct::CreateCounter();
    {
        tracked_value<CounterStruct> i = tracked_value<CounterStruct>::make("TestTesting123", counter);
        tracked_value<CounterStruct> j = i;
        REQUIRE(j->GetString() == "TestTesting123");
        REQUIRE(i.valueless_after_move() == false);
        REQUIRE(j.valueless_after_move() == false);
    }
    REQUIRE(counter->constructorCount == 1);
    REQUIRE(counter->copyConstructorCount == 1);
    REQUIRE(counter->copyAssignmentCount == 0);
    REQUIRE(counter->moveConstructorCount == 0);
    REQUIRE(counter->moveAssignmentCount == 0);
    REQUIRE(counter->destructorCount == 2);

    {
        tracked_value<int> a;
        tracked_value<int> b = std::move(a);
        tracked_value<int> c = a;

        REQUIRE(a.valueless_after_move() == true);
        REQUIRE(b.valueless_after_move() == false);
        REQUIRE(c.valueless_after_move() == true);
    }
}

TEST_CASE("tracked_value move constructor", "[beehive]")
{
    auto counter = CounterStruct::CreateCounter();
    {
        tracked_value<CounterStruct> i = tracked_value<CounterStruct>::make("TestTesting123", counter);
        tracked_value<CounterStruct> j = std::move(i);
        REQUIRE(j->GetString() == "TestTesting123");
        REQUIRE(i.valueless_after_move() == true);
        REQUIRE(j.valueless_after_move() == false);
    }
    REQUIRE(counter->constructorCount == 1);
    REQUIRE(counter->copyConstructorCount == 0);
    REQUIRE(counter->copyAssignmentCount == 0);
    REQUIRE(counter->moveConstructorCount == 0);
    REQUIRE(counter->moveAssignmentCount == 0);
    REQUIRE(counter->destructorCount == 1);
}

TEST_CASE("tracked_value copy assignment", "[beehive]")
{
    auto counter = CounterStruct::CreateCounter();
    {
        tracked_value<CounterStruct> i = tracked_value<CounterStruct>::make("TestTesting123", counter);
        tracked_value<CounterStruct> j = tracked_value<CounterStruct>::make("Hello", counter);
        j = i;
        REQUIRE(j->GetString() == "TestTesting123");
        REQUIRE(i.valueless_after_move() == false);
        REQUIRE(j.valueless_after_move() == false);
    }
    REQUIRE(counter->constructorCount == 2);
    REQUIRE(counter->copyConstructorCount == 1);
    REQUIRE(counter->copyAssignmentCount == 0);
    REQUIRE(counter->moveConstructorCount == 0);
    REQUIRE(counter->moveAssignmentCount == 0);
    REQUIRE(counter->destructorCount == 3);
}

TEST_CASE("tracked_value move assignment", "[beehive]")
{
    auto counter = CounterStruct::CreateCounter();
    {
        tracked_value<CounterStruct> i = tracked_value<CounterStruct>::make("TestTesting123", counter);
        tracked_value<CounterStruct> j = tracked_value<CounterStruct>::make("Hello", counter);
        j = std::move(i);
        REQUIRE(j->GetString() == "TestTesting123");
        REQUIRE(i.valueless_after_move() == true);
        REQUIRE(j.valueless_after_move() == false);
    }
    REQUIRE(counter->constructorCount == 2);
    REQUIRE(counter->copyConstructorCount == 0);
    REQUIRE(counter->copyAssignmentCount == 0);
    REQUIRE(counter->moveConstructorCount == 0);
    REQUIRE(counter->moveAssignmentCount == 0);
    REQUIRE(counter->destructorCount == 2);
}

TEST_CASE("tracked_value value_observer", "[beehive]")
{
    auto counter = CounterStruct::CreateCounter();
    {
        tracked_value<CounterStruct> i = CounterStruct("TestTesting123", counter);

        REQUIRE(i.valueless_after_move() == false);
        value_observer<CounterStruct> b = i;
        REQUIRE(b.expired() == false);
        auto j = b.try_get();
        REQUIRE(b.expired() == false);
        REQUIRE(j != nullptr);
        REQUIRE(j->GetString() == "TestTesting123");
    }
    REQUIRE(counter->constructorCount == 1);
    REQUIRE(counter->copyConstructorCount == 0);
    REQUIRE(counter->copyAssignmentCount == 0);
    REQUIRE(counter->moveConstructorCount == 1);
    REQUIRE(counter->moveAssignmentCount == 0);
    REQUIRE(counter->destructorCount == 2);
}

TEST_CASE("tracked_value swap", "[beehive]")
{
    auto counter = CounterStruct::CreateCounter();
    {
        tracked_value<CounterStruct> i = tracked_value<CounterStruct>::make("TestTesting123", counter);
        tracked_value<CounterStruct> j = tracked_value<CounterStruct>::make("Hello", counter);
        i.swap(j);
        REQUIRE(i->GetString() == "Hello");
        REQUIRE(j->GetString() == "TestTesting123");
    }
    REQUIRE(counter->constructorCount == 2);
    REQUIRE(counter->copyConstructorCount == 0);
    REQUIRE(counter->copyAssignmentCount == 0);
    REQUIRE(counter->moveConstructorCount == 0);
    REQUIRE(counter->moveAssignmentCount == 0);
    REQUIRE(counter->destructorCount == 2);
}

TEST_CASE("value_observer swap", "[beehive]")
{
    auto counter = CounterStruct::CreateCounter();
    {
        tracked_value<CounterStruct> i = tracked_value<CounterStruct>::make("TestTesting123", counter);
        tracked_value<CounterStruct> j = tracked_value<CounterStruct>::make("Hello", counter);
        value_observer<CounterStruct> b1 = i;
        value_observer<CounterStruct> b2 = j;
        b1.swap(b2);
        REQUIRE(b1.try_get() != nullptr);
        REQUIRE(b2.try_get() != nullptr);
        REQUIRE(b1.try_get()->GetString() == "Hello");
        REQUIRE(b2.try_get()->GetString() == "TestTesting123");
    }
    REQUIRE(counter->constructorCount == 2);
    REQUIRE(counter->copyConstructorCount == 0);
    REQUIRE(counter->copyAssignmentCount == 0);
    REQUIRE(counter->moveConstructorCount == 0);
    REQUIRE(counter->moveAssignmentCount == 0);
    REQUIRE(counter->destructorCount == 2);
}

TEST_CASE("value_observer outlive tracked_value", "[beehive]")
{
    SECTION("value_observer outlive tracked_value")
    {
        value_observer<int> b1;
        {
            tracked_value<int> i = tracked_value<int>::make(42);
            b1 = i;
            REQUIRE(b1.expired() == false);
            REQUIRE(b1.try_get() != nullptr);
            REQUIRE(*b1.try_get() == 42);
        }
        REQUIRE(b1.expired() == true);
        REQUIRE(b1.try_get() == nullptr);
    }

    SECTION("value_observer outlive tracked_value through implicit destruction")
    {
        std::vector<tracked_value<int>> vec;
        vec.emplace_back(tracked_value<int>::make(42));
        value_observer<int> b1 = vec[0];
        vec.clear(); // Destroy the tracked_value<int> in the vector
        REQUIRE(b1.try_get() == nullptr);
        REQUIRE(b1.expired() == true);
    }
}