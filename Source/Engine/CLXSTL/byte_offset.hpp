#pragma once
#include <limits>

namespace clxstd
{

    struct byte_offset final
    {
        std::size_t value = std::numeric_limits<std::size_t>::max();
    };


    template<typename MemberType, typename OwnerType>
    [[nodiscard]] constexpr byte_offset get_byte_offset(MemberType OwnerType::* member)
    {
        return byte_offset{ (std::size_t) & reinterpret_cast<const volatile char&>((((OwnerType*)0)->*member)) };
    }

    template<typename T>
    constexpr T*& operator+=(T*& ptr, const byte_offset offset)
    {
        ptr = reinterpret_cast<T*>(reinterpret_cast<char*>(ptr) + offset.value);
        return ptr;
    }

    template<typename T>
    constexpr const T*& operator+=(const T*& ptr, const byte_offset offset)
    {
        ptr = reinterpret_cast<const T*>(reinterpret_cast<const char*>(ptr) + offset.value);
        return ptr;
    }

    template<typename T>
    [[nodiscard]] constexpr T* operator+(T* ptr, const byte_offset offset)
    {
        ptr += offset;
        return ptr;
    }

    template<typename T>
    [[nodiscard]] constexpr const T* operator+(const T* ptr, const byte_offset offset)
    {
        ptr += offset;
        return ptr;
    }

    constexpr byte_offset& operator+=(byte_offset& offset1, const byte_offset offset2)
    {
        offset1.value += offset2.value;
        return offset1;
    }

    constexpr byte_offset& operator-=(byte_offset& offset1, const byte_offset offset2)
    {
        offset1.value -= offset2.value;
        return offset1;
    }

    constexpr byte_offset operator+(byte_offset offset1, const byte_offset offset2)
    {
        return offset1 += offset2;
    }

    constexpr byte_offset operator-(byte_offset offset1, const byte_offset offset2)
    {
        return offset1 -= offset2;
    }

    [[nodiscard]] constexpr bool operator==(const byte_offset offset1, const byte_offset offset2)
    {
        return offset1.value == offset2.value;
    }
}