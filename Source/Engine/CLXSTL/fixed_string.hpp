#pragma once
#include <algorithm>
#include <array>
#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>
#include <format>

namespace clxstd
{
    template<std::size_t N>
    class fixed_string final
    {
    public:

        constexpr fixed_string(std::array<char, N + 1> data, size_t size)
            : mData(data)
            , mSize(size)
        {}

    public:

        static constexpr size_t MaxSize = N;

        constexpr fixed_string() = default;

        template<std::size_t M> requires (M > 0 && (M - 1) <= N)
            consteval fixed_string(const char(&str)[M])
            : mSize(M - 1)
        {
            std::copy_n(str, M, mData.data()); // includes '\0'
        }

        template<size_t N2>
        constexpr fixed_string(const fixed_string<N2>& other)
            : mSize(std::min(N, other.size()))
        {
            std::copy_n(other.data(), mSize, mData.data());
            mData[mSize] = '\0';
        }

        [[nodiscard]] static constexpr fixed_string from_string_view(const std::string_view sv)
        {
            if (sv.size() > N) throw std::length_error("fixed_string: input too long");
            std::array<char, N + 1> data{};
            std::copy_n(sv.begin(), sv.size(), data.data());
            data[sv.size()] = '\0';
            return fixed_string<N>(data, sv.size());
        }

        [[nodiscard]] static constexpr fixed_string from_string(const std::string& str)
        {
            std::array<char, N + 1> data{};
            size_t size = std::min(str.size(), N);
            std::copy_n(str.data(), size, data.data());
            return fixed_string<N>(data, size);
        }

        [[nodiscard]] static constexpr fixed_string from_char_array(const char(&str)[N + 1])
        {
            std::array<char, N + 1> data{};
            std::copy_n(str, N + 1, data.data());
            return fixed_string<N>(data, N);
        }

        [[nodiscard]] static constexpr fixed_string from_c_string(const char* str)
        {
            std::size_t len = std::strlen(str);
            return fixed_string<N>::from_c_string(str, len);
        }

        [[nodiscard]] static constexpr fixed_string from_c_string(const char* str, std::size_t length)
        {
            if (length > N) throw std::length_error("fixed_string: input too long");
            std::array<char, N + 1> data{};
            std::copy_n(str, length, data.data());
            data[length] = '\0';
            return fixed_string<N>(data, length);
        }

        [[nodiscard]] constexpr std::size_t size() const noexcept { return mSize; }
        [[nodiscard]] constexpr std::size_t capacity() const noexcept { return N; }
        [[nodiscard]] constexpr bool empty() const noexcept { return mSize == 0; }

        [[nodiscard]] constexpr const char* c_str() const noexcept { return mData.data(); }
        [[nodiscard]] constexpr char* data() noexcept { return mData.data(); }
        [[nodiscard]] constexpr const char* data() const noexcept { return mData.data(); }

        [[nodiscard]] constexpr const char& operator[](std::size_t i) const noexcept { return mData[i]; }
        [[nodiscard]] constexpr char& operator[](std::size_t i) noexcept { return mData[i]; }

        [[nodiscard]] constexpr std::string_view view() const noexcept { return std::string_view(mData.data(), mSize); }

        constexpr auto operator<=>(const fixed_string&) const noexcept = default;

        [[nodiscard]] constexpr auto begin()
        {
            return mData.begin();
        }

        [[nodiscard]] constexpr auto end()
        {
            return mData.begin() + mSize;
        }

        [[nodiscard]] constexpr auto begin() const
        {
            return mData.begin();
        }

        [[nodiscard]] constexpr auto end() const
        {
            return mData.begin() + mSize;
        }

    private:

        std::array<char, N + 1> mData{};
        std::size_t mSize = 0;
    };

    template<std::size_t Size>
    fixed_string(const char(&)[Size]) -> fixed_string<Size - 1>;

    using fixed_string_32 = fixed_string<32>;
    using fixed_string_64 = fixed_string<64>;
    using fixed_string_128 = fixed_string<128>;
    using fixed_string_256 = fixed_string<256>;

    template<size_t N>
    [[nodiscard]] constexpr std::string operator+(const std::string& lhs, const fixed_string<N>& rhs)
    {
        return lhs + std::string(rhs.view());
    }

    template<size_t N>
    [[nodiscard]] constexpr std::string operator+(const fixed_string<N>& lhs, const std::string& rhs)
    {
        return std::string(lhs.view()) + rhs;
    }
}

template<size_t N>
struct std::hash<clxstd::fixed_string<N>>
{
    std::size_t operator()(const clxstd::fixed_string<N>& str) const noexcept
    {
        return std::hash<std::string_view>()(str.view());
    }
};

template<size_t N>
struct std::formatter<clxstd::fixed_string<N>> : std::formatter<std::string_view>
{
    template<typename FormatContext>
    auto format(const clxstd::fixed_string<N>& str, FormatContext& ctx)
    {
        return std::formatter<std::string_view>::format(str.View(), ctx);
    }
};