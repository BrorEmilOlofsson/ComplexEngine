#pragma once
#include <concepts>
#include <limits>

namespace clxstd
{
    template<typename IDType, typename TagType>
    struct id
    {
        using value_type = IDType;
        using tag_type = TagType;

        friend constexpr bool operator==(id<IDType, TagType> a, id<IDType, TagType> b)
        {
            return a.value == b.value;
        }

        constexpr id operator++(int)
        {
            id temp = *this;
            ++value;
            return temp;
        }

        constexpr id& operator++()
        {
            ++value;
            return *this;
        }

    public:
        IDType value = std::numeric_limits<IDType>::max();
    };

    //template<typename IDType, typename Tag>
    //[[nodiscard]] constexpr bool operator==(id<IDType, Tag> a, id<IDType, Tag> b)
    //{
    //    return a.value == b.value;
    //}

    //template<typename IDType, typename Tag>
    //[[nodiscard]] constexpr bool operator!=(id<IDType, Tag> a, id<IDType, Tag> b)
    //{
    //    return !(a == b);
    //}

    template<typename IDType, typename Tag>
    [[nodiscard]] constexpr bool operator<(id<IDType, Tag> a, id<IDType, Tag> b)
    {
        return a.value < b.value;
    }

    template<std::integral IDType>
    constexpr IDType invalid_id()
    {
        return std::numeric_limits<IDType>::max();
    }

    template<typename IDWrapperType>
    [[nodiscard]] constexpr IDWrapperType invalid_id()
    {
        return IDWrapperType{ invalid_id<typename IDWrapperType::value_type>() };
    }
}


template<typename T, typename Tag>
class std::numeric_limits<clxstd::id<T, Tag>>
{
public:

    static constexpr bool is_specialized = true;

    static constexpr clxstd::id<T, Tag> min() noexcept
    {
        return clxstd::id<T, Tag>{ std::numeric_limits<T>::min() };
    }

    static constexpr clxstd::id<T, Tag> max() noexcept
    {
        return clxstd::id<T, Tag>{ std::numeric_limits<T>::max() };
    }
};

namespace std
{
    template<typename IDType, typename Tag>
    struct hash<clxstd::id<IDType, Tag>>
    {
        [[nodiscard]] std::size_t operator()(const clxstd::id<IDType, Tag>& id) const noexcept
        {
            return std::hash<IDType>{}(id.value);
        }
    };
}
