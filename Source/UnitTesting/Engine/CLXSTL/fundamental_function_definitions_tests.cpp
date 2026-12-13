#include <External/Catch2/catch_amalgamated.hpp>
#include <string>
#include <type_traits>

#include "Engine/CLXSTL/fundamental_function_definitions.hpp"

using namespace clxstd;

struct TrivialType
{
    int value = 2;
};

struct NonTrivialType
{
    std::string value = "HelloThereStringStringStringStringStringStringString";
};

TEST_CASE("Inplace construct function")
{
    {
        // Trivial test

        static_assert(std::is_trivially_copyable_v<TrivialType>);

        default_construct_func f = create_default_construct_func<TrivialType>();
        {
            std::byte bytes[sizeof(TrivialType)]{};
            void* firstByte = &bytes[0];
            f(firstByte);

            TrivialType& s = *static_cast<TrivialType*>(firstByte);

            REQUIRE(s.value == 2);
        }
    }

    {
        // Non-trivial test

        static_assert(!std::is_trivially_copyable_v<NonTrivialType>);

        default_construct_func f = create_default_construct_func<NonTrivialType>();
        {
            std::byte bytes[sizeof(NonTrivialType)]{};
            void* firstByte = &bytes[0];
            f(firstByte);

            NonTrivialType& s = *static_cast<NonTrivialType*>(firstByte);

            REQUIRE(s.value == "HelloThereStringStringStringStringStringStringString");
        }
    }
}

struct DestroyTrivialType
{
    ~DestroyTrivialType()
    {
        wasCalled.get() = true;
    }

    std::reference_wrapper<bool> wasCalled;
};


struct DestroyNonTrivialType
{
    ~DestroyNonTrivialType()
    {
        wasCalled.get() = true;
    }

    std::reference_wrapper<bool> wasCalled;
    NonTrivialType nonTrivialType;
};

TEST_CASE("Destroy function")
{
    {
        // Trivial test

        static_assert(std::is_trivially_copyable_v<TrivialType>);

        destroy_func f = create_destroy_func<TrivialType>();
        {
            TrivialType trivial;
            f(&trivial);

            REQUIRE(trivial.value == 2);
        }
    }

    {
        // Non-trivial test

        static_assert(!std::is_trivially_copyable_v<NonTrivialType>);

        destroy_func f = create_destroy_func<NonTrivialType>();
        {
            NonTrivialType nonTrivial;
            f(&nonTrivial);

            REQUIRE(nonTrivial.value.empty());
        }
    }

    {
        {

            // Test that the destructor is called

            destroy_func f = create_destroy_func<DestroyTrivialType>();
            bool wasCalled = false;
            DestroyTrivialType value{ std::ref(wasCalled) };

            f(&value);

            REQUIRE(wasCalled);
        }

        {
            // Test that the destructor is called

            destroy_func f = create_destroy_func<DestroyNonTrivialType>();
            bool wasCalled = false;
            DestroyNonTrivialType value{ std::ref(wasCalled) };

            f(&value);

            REQUIRE(wasCalled);

        }
    }
}

TEST_CASE("Copy construct function")
{
    {
        // Trivial test

        static_assert(std::is_trivially_copyable_v<TrivialType>);

        copy_construct_func f = create_copy_construct_func<TrivialType>();
        {
            std::byte bytes[sizeof(TrivialType)]{};
            void* firstByte = &bytes[0];
            const TrivialType source{ 50 };
            f(firstByte, &source);

            TrivialType& trivial = *static_cast<TrivialType*>(firstByte);

            REQUIRE(trivial.value == 50);
            REQUIRE(source.value == 50);
        }
    }

    {
        // Non-trivial test

        static_assert(!std::is_trivially_copyable_v<NonTrivialType>);

        copy_construct_func f = create_copy_construct_func<NonTrivialType>();
        {
            std::byte bytes[sizeof(NonTrivialType)]{};
            void* firstByte = &bytes[0];
            const NonTrivialType source{ "SFDKFFSJF" };
            f(firstByte, &source);

            NonTrivialType& nonTrivial = *static_cast<NonTrivialType*>(firstByte);

            REQUIRE(nonTrivial.value == "SFDKFFSJF");
            REQUIRE(source.value == "SFDKFFSJF");
        }
    }
}

TEST_CASE("Copy assign function")
{
    {
        // Trivial test

        static_assert(std::is_trivially_copyable_v<TrivialType>);

        copy_assign_func f = create_copy_assign_func<TrivialType>();
        {
            TrivialType trivial;
            TrivialType source{ 50 };
            f(&trivial, &source);

            REQUIRE(trivial.value == 50);
            REQUIRE(source.value == 50);
        }
    }

    {
        // Non-trivial test

        static_assert(!std::is_trivially_copyable_v<NonTrivialType>);

        copy_assign_func f = create_copy_assign_func<NonTrivialType>();
        {
            NonTrivialType nonTrivial;
            NonTrivialType source{ "SFDKFFSJF" };
            f(&nonTrivial, &source);

            REQUIRE(nonTrivial.value == "SFDKFFSJF");
            REQUIRE(source.value == "SFDKFFSJF");
        }
    }
}

TEST_CASE("Move construct function")
{
    {
        // Trivial test

        static_assert(std::is_trivially_copyable_v<TrivialType>);

        move_construct_func f = create_move_construct_func<TrivialType>();
        {
            std::byte bytes[sizeof(TrivialType)]{};
            void* firstByte = &bytes[0];
            TrivialType source{ 50 };
            f(firstByte, &source);

            TrivialType& trivial = *static_cast<TrivialType*>(firstByte);

            REQUIRE(trivial.value == 50);
            REQUIRE(source.value == 50);
        }
    }

    {
        // Non-trivial test

        static_assert(!std::is_trivially_copyable_v<NonTrivialType>);

        move_construct_func f = create_move_construct_func<NonTrivialType>();
        {
            std::byte bytes[sizeof(NonTrivialType)]{};
            void* firstByte = &bytes[0];
            NonTrivialType source{ "SFDKFFSJF" };
            f(firstByte, &source);

            NonTrivialType& nonTrivial = *static_cast<NonTrivialType*>(firstByte);

            REQUIRE(nonTrivial.value == "SFDKFFSJF");
            REQUIRE(source.value.empty());
        }
    }
}

TEST_CASE("Move function")
{
    {
        // Trivial test

        static_assert(std::is_trivially_copyable_v<TrivialType>);

        move_assign_func f = create_move_assign_func<TrivialType>();
        {
            TrivialType trivial;
            TrivialType source{ 50 };
            f(&trivial, &source);

            REQUIRE(trivial.value == 50);
            REQUIRE(source.value == 50);
        }

    }

    {
        // Non-trivial test

        static_assert(!std::is_trivially_copyable_v<NonTrivialType>);

        move_assign_func f = create_move_assign_func<NonTrivialType>();
        {
            NonTrivialType nonTrivial;
            NonTrivialType source{ "SFDKFFSJF" };
            f(&nonTrivial, &source);

            REQUIRE(nonTrivial.value == "SFDKFFSJF");
            REQUIRE(source.value.empty());
        }
    }
}

TEST_CASE("Swap function")
{
    {
        // Trivial test

        static_assert(std::is_trivially_copyable_v<TrivialType>);

        {
            swap_func f = create_swap_func<TrivialType>();
            TrivialType t1{ 30 };
            TrivialType t2{ 50 };
            f(&t1, &t2);

            REQUIRE(t1.value == 50);
            REQUIRE(t2.value == 30);
        }

        {
            swap_func f = create_swap_func<NonTrivialType>();
            NonTrivialType t1{ "Hello1" };
            NonTrivialType t2{ "Hello2" };
            f(&t1, &t2);

            REQUIRE(t1.value == "Hello2");
            REQUIRE(t2.value == "Hello1");
        }

    }
}