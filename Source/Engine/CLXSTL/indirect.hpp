#pragma once
#include <type_traits>
#include <memory>
#include <utility>

namespace clxstd
{

    template<typename T>
    class indirect final
    {
    public:

        constexpr indirect()
            : mUniquePtr(std::make_unique<T>())
        {}


        template<typename... Args> requires std::is_constructible_v<T, Args...>
        constexpr indirect(Args&&... args)
            : mUniquePtr(std::make_unique<T>(std::forward<Args>(args)...))
        {}

        constexpr indirect(const indirect& other)
            : mUniquePtr(!other.valueless_after_move() ? std::make_unique<T>(*other) : std::unique_ptr<T>())
        {}

        constexpr indirect(indirect&&) noexcept = default;

        constexpr indirect& operator=(const indirect& other)
        {
            mUniquePtr = !other.valueless_after_move() ? std::make_unique<T>(*other) : std::unique_ptr<T>();

            return *this;
        }

        constexpr indirect& operator=(indirect&&) noexcept = default;

        [[nodiscard]] constexpr T* operator->() noexcept
        {
            return mUniquePtr.get();
        }

        [[nodiscard]] constexpr const T* operator->() const noexcept
        {
            return mUniquePtr.get();
        }

        [[nodiscard]] constexpr T& operator*() & noexcept
        {
            return *mUniquePtr;
        }

        [[nodiscard]] constexpr const T& operator*() const& noexcept
        {
            return *mUniquePtr;
        }

        [[nodiscard]] constexpr T&& operator*() && noexcept
        {
            return std::move(*mUniquePtr);
        }
        [[nodiscard]] constexpr const T&& operator*() const&& noexcept
        {
            return std::move(*mUniquePtr);
        }

        [[nodiscard]] constexpr auto operator<=>(const indirect&) const = default;

        [[nodiscard]] constexpr bool valueless_after_move() const noexcept
        {
            return mUniquePtr == nullptr;
        }

        void swap(indirect& other) noexcept
        {
            mUniquePtr.swap(other.mUniquePtr);
        }

    private:

        std::unique_ptr<T> mUniquePtr;
    };
}