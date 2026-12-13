#pragma once
#include <type_traits>
#include <utility>
#include "assert.hpp"

namespace clxstd
{

    namespace st
    {
        template<typename T, template<typename> typename CRTPType>
        struct trait
        {
            [[nodiscard]] constexpr T& underlying() { return static_cast<T&>(*this); }
            [[nodiscard]] constexpr const T& underlying() const { return static_cast<const T&>(*this); }
        };

        template<typename T>
        struct equatable : trait<T, equatable>
        {
            [[nodiscard]] constexpr bool operator==(const T& other) const
            {
                return this->underlying().value() == other.value();
            }
            [[nodiscard]] constexpr bool operator!=(const T& other) const
            {
                return !(*this == other);
            }
        };

        template<typename T>
        struct comparable : trait<T, comparable>
        {
            [[nodiscard]] constexpr bool operator<(const T& other) const
            {
                return this->underlying().value() < other.value();
            }
            [[nodiscard]] constexpr bool operator<=(const T& other) const
            {
                return this->underlying().value() <= other.value();
            }
            [[nodiscard]] constexpr bool operator>(const T& other) const
            {
                return this->underlying().value() > other.value();
            }
            [[nodiscard]] constexpr bool operator>=(const T& other) const
            {
                return this->underlying().value() >= other.value();
            }
        };

        template<typename T>
        struct equality_comparable : equatable<T>, comparable<T> {};

        template<typename T>
        struct addable
        {
            [[nodiscard]] friend constexpr T operator+(const T& lhs, const T& rhs)
            {
                return T(lhs.value() + rhs.value());
            }

            friend constexpr T& operator+=(T& lhs, const T& rhs)
            {
                return lhs = lhs + rhs;
            }
        };

        template<typename T>
        struct subtractable
        {
            [[nodiscard]] friend constexpr T operator-(const T& lhs, const T& rhs)
            {
                return T(lhs.value() - rhs.value());
            }

            friend constexpr T& operator-=(T& lhs, const T& rhs)
            {
                return lhs = lhs - rhs;
            }
        };

        template<typename T>
        struct multiplicable
        {
            [[nodiscard]] friend constexpr T operator*(const T& lhs, const T& rhs)
            {
                return T(lhs.value() * rhs.value());
            }

            friend constexpr T& operator*=(T& lhs, const T& rhs)
            {
                return lhs = lhs * rhs;
            }
        };

        template<typename T>
        struct divisable
        {
            [[nodiscard]] friend constexpr T operator/(const T& lhs, const T& rhs)
            {
                return T(lhs.value() / rhs.value());
            }

            friend constexpr T& operator/=(T& lhs, const T& rhs)
            {
                return lhs = lhs / rhs;
            }
        };

        template<typename T>
        struct negatable
        {
            [[nodiscard]] friend constexpr T operator-(const T& operand)
            {
                return T(-operand.value());
            }
        };

        template<typename T>
        struct arithmetic : addable<T>, subtractable<T>, multiplicable<T>, divisable<T> {};

        template<typename U>
        concept scalar = std::is_arithmetic_v<U>;

        template<typename T>
        struct scalar_addable
        {
            template<scalar U>
            [[nodiscard]] friend constexpr T operator+(const T& lhs, U rhs)
            {
                return T(static_cast<typename T::type>(lhs.value() + rhs));
            }

            template<scalar U>
            [[nodiscard]] friend constexpr T operator+(U lhs, const T& rhs)
            {
                return rhs + lhs;
            }

            template<scalar U>
            friend constexpr T& operator+=(T& lhs, U rhs)
            {
                return lhs = lhs + rhs;
            }
        };

        template<typename T>
        struct scalar_subtractable
        {
            template<scalar U>
            [[nodiscard]] friend constexpr T operator-(const T& lhs, U rhs)
            {
                return T(static_cast<typename T::type>(lhs.value() - rhs));
            }

            template<scalar U>
            friend constexpr T& operator-=(T& lhs, U rhs)
            {
                return lhs = lhs - rhs;
            }
        };

        template<typename T>
        struct scalar_multiplicable
        {
            template<scalar U>
            [[nodiscard]] friend constexpr T operator*(const T& lhs, U rhs)
            {
                return T(static_cast<typename T::type>(lhs.value() * rhs));
            }

            template<scalar U>
            [[nodiscard]] friend constexpr T operator*(U lhs, const T& rhs)
            {
                return rhs * lhs;
            }

            template<scalar U>
            friend constexpr T& operator*=(T& lhs, U rhs)
            {
                return lhs = lhs * rhs;
            }
        };

        template<typename T>
        struct scalar_divisable
        {
            template<scalar U>
            [[nodiscard]] friend constexpr T operator/(const T& lhs, U rhs)
            {
                return T(static_cast<typename T::type>(lhs.value() / rhs));
            }

            template<scalar U>
            friend constexpr T& operator/=(T& lhs, U rhs)
            {
                return lhs = lhs / rhs;
            }
        };

        template<typename T>
        struct arithmetic_scalar : scalar_addable<T>, scalar_subtractable<T>, scalar_multiplicable<T>, scalar_divisable<T> {};
    }

    template<typename T, typename Tag, template<typename> typename... Traits>
    class strong_type final : public Traits<strong_type<T, Tag, Traits...>>...
    {
    public:

        using type = T;

        constexpr strong_type() = default;

        constexpr explicit strong_type(const T& value)
            : mValue(value)
        {}

        constexpr explicit strong_type(T&& value)
            : mValue(std::move(value))
        {}

        [[nodiscard]] constexpr T& value() noexcept
        {
            return mValue;
        }

        [[nodiscard]] constexpr const T& value() const noexcept
        {
            return mValue;
        }

    private:

        T mValue{};
    };

    template<typename T, typename Checker, typename Tag, template<typename> typename... Traits>
    class strong_checked_type final : public Traits<strong_checked_type<T, Checker, Tag, Traits...>>...
    {
    public:

        using type = T;

        constexpr strong_checked_type()
            : mValue(Checker{}(T{}))
        {}

        constexpr explicit strong_checked_type(const T& value)
            : mValue(Checker{}(value))
        {}

        constexpr explicit strong_checked_type(T&& value)
            : mValue(Checker{}(std::move(value)))
        {}

        [[nodiscard]] constexpr const T& value() const
        {
            return mValue;
        }

    private:

        T mValue{};
    };

    template<typename T, typename AssertPredicate, typename Tag, template<typename> typename... Traits>
    class strong_type_asserted final : public Traits<strong_type_asserted<T, AssertPredicate, Tag, Traits...>>...
    {
    public:

        using type = T;

        constexpr strong_type_asserted()
            : mValue(T{})
        {
            assert_value();
        }

        constexpr explicit strong_type_asserted(const T& value)
            : mValue(value)
        {
            assert_value();
        }

        constexpr explicit strong_type_asserted(T&& value)
            : mValue(std::move(value))
        {
            assert_value();
        }

        [[nodiscard]] constexpr const T& value() const
        {
            return mValue;
        }

    private:

        constexpr void assert_value() const
        {
            ASSERT(mAssertPredicate(mValue), "Strong asserted type invariant violated");
        }

    private:

        T mValue{};
        [[no_unique_address]] AssertPredicate mAssertPredicate{};
    };


}
