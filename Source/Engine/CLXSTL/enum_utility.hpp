#pragma once
#include <type_traits>
#include <ranges>

namespace clxstd
{

    template<typename T>
    struct enum_count;

    template<typename T> requires std::is_enum_v<T>
    struct enum_iterator_value
    {
        std::size_t index = 0;
        T value = static_cast<T>(0);
    };

    template<typename T>
    struct is_enum_bitfield : std::false_type {};

    template<typename T>
    constexpr bool is_enum_bitfield_v = is_enum_bitfield<T>::value;

    template<typename T>
    concept enum_bitmaskable = std::is_enum_v<T> && std::is_unsigned_v<std::underlying_type_t<T>> && is_enum_bitfield_v<T>;

    template<typename T> requires std::is_enum_v<T>&& std::is_unsigned_v<std::underlying_type_t<T>> && (!is_enum_bitfield_v<T>)
    constexpr auto enum_view()
    {
        constexpr std::size_t count = enum_count<T>::value;
        return std::views::iota(static_cast<std::size_t>(0), count)
            | std::views::transform([](std::size_t index) -> enum_iterator_value<T>
                {
                    return enum_iterator_value<T>{ index, static_cast<T>(index) };
                });
    }

    template<enum_bitmaskable T>
    [[nodiscard]] constexpr T operator|(const T lhs, const T rhs) noexcept
    {
        using UnderlyingType = std::underlying_type_t<T>;
        return static_cast<T>(static_cast<UnderlyingType>(lhs) | static_cast<UnderlyingType>(rhs));
    }

    template<enum_bitmaskable T>
    [[nodiscard]] constexpr T operator&(const T lhs, const T rhs) noexcept
    {
        using UnderlyingType = std::underlying_type_t<T>;
        return static_cast<T>(static_cast<UnderlyingType>(lhs) & static_cast<UnderlyingType>(rhs));
    }

    template<enum_bitmaskable T>
    [[nodiscard]] constexpr T operator^(const T lhs, const T rhs) noexcept
    {
        using UnderlyingType = std::underlying_type_t<T>;
        return static_cast<T>(static_cast<UnderlyingType>(lhs) ^ static_cast<UnderlyingType>(rhs));
    }

    template<enum_bitmaskable T>
    [[nodiscard]] constexpr T operator~(const T value) noexcept
    {
        using UnderlyingType = std::underlying_type_t<T>;
        return static_cast<T>(~static_cast<UnderlyingType>(value));
    }

    template<enum_bitmaskable T>
    constexpr T& operator|=(T& lhs, const T rhs) noexcept
    {
        lhs = lhs | rhs;
        return lhs;
    }

    template<enum_bitmaskable T>
    constexpr T& operator&=(T& lhs, const T rhs) noexcept
    {
        lhs = lhs & rhs;
        return lhs;
    }

    template<enum_bitmaskable T>
    constexpr T& operator^=(T& lhs, const T rhs) noexcept
    {
        lhs = lhs ^ rhs;
        return lhs;
    }

    template<enum_bitmaskable T>
    [[nodiscard]] constexpr bool has_any_flag(const T value, const T flag) noexcept
    {
        return (value & flag) != static_cast<T>(0);
    }

    template<enum_bitmaskable T>
    [[nodiscard]] constexpr bool has_flag(const T value, const T flag) noexcept
    {
        return (value & flag) == flag;
    }
}