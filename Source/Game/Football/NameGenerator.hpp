#pragma once
#include <string>
#include <random>
#include <span>
#include "Engine/CLXSTL/random.hpp"

constexpr std::string GenerateName(const std::span<const std::string_view> pFirstNames, const std::span<const std::string_view> pLastNames)
{
    if (empty(pFirstNames) || empty(pLastNames))
    {
        return "Null Name";
    }
    
    auto randEngine = clxstd::create_default_random_engine();
    const std::size_t firstNameIndex = clxstd::get_random_number(std::size_t{ 0 }, size(pFirstNames) - 1, randEngine);
    const std::size_t lastNameIndex = clxstd::get_random_number(std::size_t{ 0 }, size(pLastNames) - 1, randEngine);

    return std::string(pFirstNames[firstNameIndex]) + " " + std::string(pLastNames[lastNameIndex]);
}