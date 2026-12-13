#pragma once
#include <algorithm>
#include <memory>
#include <type_traits>
#include <cstring>
#include <utility>
#include <concepts>
#include <any>

#include "function_ptr.hpp"

namespace clxstd
{

    using default_construct_func = function_ptr<void(void*), struct default_construct_tag>;
    using destroy_func = function_ptr<void(void*), struct destroy_tag>;
    using copy_construct_func = function_ptr<void(void*, const void*), struct copy_construct_tag>;
    using copy_assign_func = function_ptr<void(void*, const void*), struct copy_assign_tag>;
    using move_construct_func = function_ptr<void(void*, void*), struct move_construct_tag>;
    using move_assign_func = function_ptr<void(void*, void*), struct move_assign_tag>;
    using swap_func = function_ptr<void(void*, void*), struct swap_tag>;
    using equals_func = function_ptr<bool(const void*, const void*), struct equals_tag>;
    using to_any_func = function_ptr<std::any(const void*), struct to_any_tag>;
    using from_any_func = function_ptr<void(void*, const std::any&), struct from_any_tag>;

    template<typename T> requires std::is_default_constructible_v<T>
    [[nodiscard]] constexpr default_construct_func create_default_construct_func()
    {
        return default_construct_func(
            [](void* ptr) -> void
            {
                T* constructAtPtr = reinterpret_cast<T*>(ptr);
                std::construct_at(constructAtPtr);
            });
    }

    template<typename T> requires std::is_destructible_v<T>
    [[nodiscard]] constexpr destroy_func create_destroy_func()
    {
        return destroy_func(
            [](void* ptr) -> void
            {
                T* destroyAtPtr = reinterpret_cast<T*>(ptr);
                std::destroy_at(destroyAtPtr);
            });
    }

    template<typename T> requires  std::is_copy_constructible_v<T>
    [[nodiscard]] constexpr copy_construct_func create_copy_construct_func()
    {
        return copy_construct_func(
            [](void* destinationPtr, const void* sourcePtr) -> void
            {
                const T& sourceValue = *reinterpret_cast<const T*>(sourcePtr);
                std::construct_at(reinterpret_cast<T*>(destinationPtr), sourceValue);
            });
    }

    template<typename T> requires std::is_copy_assignable_v<T>
    [[nodiscard]] constexpr copy_assign_func create_copy_assign_func()
    {
        return copy_assign_func(
            [](void* destinationPtr, const void* sourcePtr) -> void
            {
                if constexpr (std::is_trivially_copyable_v<T>)
                {
                    std::memcpy(destinationPtr, sourcePtr, sizeof(T));
                }
                else
                {
                    const T& sourceValue = *reinterpret_cast<const T*>(sourcePtr);
                    T& destValue = *reinterpret_cast<T*>(destinationPtr);
                    destValue = sourceValue;
                }
            });
    }

    template<typename T> requires std::is_move_constructible_v<T>
    [[nodiscard]] constexpr move_construct_func create_move_construct_func()
    {
        return move_construct_func(
            [](void* destinationPtr, void* sourcePtr) -> void
            {
                T& sourceValue = *reinterpret_cast<T*>(sourcePtr);
                std::construct_at(reinterpret_cast<T*>(destinationPtr), std::move(sourceValue));
            });
    }

    template<typename T> requires std::is_move_assignable_v<T>
    [[nodiscard]] constexpr move_assign_func create_move_assign_func()
    {
        return move_assign_func(
            [](void* destinationPtr, void* sourcePtr) -> void
            {
                T& sourceValue = *reinterpret_cast<T*>(sourcePtr);
                T& destValue = *reinterpret_cast<T*>(destinationPtr);
                destValue = std::move(sourceValue);
            });
    }

    template<typename T>
    [[nodiscard]] constexpr swap_func create_swap_func()
    {
        return swap_func(
            [](void* dataPtr1, void* dataPtr2) -> void
            {
                T& value1 = *reinterpret_cast<T*>(dataPtr1);
                T& value2 = *reinterpret_cast<T*>(dataPtr2);
                using std::swap;

                swap(value1, value2);
            });
    }

    template<std::equality_comparable T>
    [[nodiscard]] constexpr equals_func create_equals_func()
    {
        return equals_func(
            [](const void* dataPtr1, const void* dataPtr2) -> bool
            {
                const T& value1 = *reinterpret_cast<const T*>(dataPtr1);
                const T& value2 = *reinterpret_cast<const T*>(dataPtr2);
                return value1 == value2;
            });
    }

    template<typename T>
    [[nodiscard]] constexpr to_any_func create_to_any_func()
    {
        return to_any_func(
            [](const void* dataPtr) -> std::any
            {
                const T& value = *reinterpret_cast<const T*>(dataPtr);
                return std::any(value);
            });
    }

    template<typename T>
    [[nodiscard]] constexpr from_any_func create_from_any_func()
    {
        return from_any_func(
            [](void* dataPtr, const std::any& any) -> void
            {
                T& value = *reinterpret_cast<T*>(dataPtr);
                value = std::any_cast<T>(any);
            });
    }

}