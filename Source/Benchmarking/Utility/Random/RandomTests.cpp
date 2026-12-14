#include <External/Catch2/catch_amalgamated.hpp>
#include "Engine/CLXSTL/random.hpp"
#include "Engine/CLXSTL/utility.hpp"

using namespace clxstd;

std::vector<int> GetRandomInts(auto& randomEngine)
{
    std::vector<int> values;
    for (int i = 0; i < 100; ++i)
    {
        values.push_back(get_random_number(1, 100, randomEngine));
    }
    return values;
}

std::vector<std::string> GetRandomStrings(auto& randomEngine)
{
    std::vector<std::string> values;
    for (int i = 0; i < 100; ++i)
    {
        const int length = get_random_number(5, 10, randomEngine);
        std::string str;
        for (int j = 0; j < length; ++j)
        {
            const char c = static_cast<char>(get_random_number(97, 122, randomEngine));
            str.push_back(c);
        }
        values.push_back(str);
    }
    return values;
}

TEST_CASE("Benchmarking Random")
{
    xor_shift_32 randomEngine(5);

    //std::vector<int> values = GetRandomInts(randomEngine);
    auto values = GetRandomStrings(randomEngine);

    auto defaultValue = get_random_value(values, randomEngine);
    auto filter = [defaultValue](const auto& value) 
        { 
            auto total = 0;
            for (const char& c : value)
            {
                total += static_cast<int>(std::tolower(c));
            }
            return clxstd::is_odd(total) || value != defaultValue;
        };

    BENCHMARK("GetRandomValue filtered 1")
    {
        return get_random_value(values, filter, randomEngine);
    };

    BENCHMARK("GetRandomValue filtered 2")
    {
        return get_random_value2(values, filter, randomEngine);
    };

    BENCHMARK("GetRandomValue filtered 3")
    {
        return get_random_value3(values, filter, randomEngine);
    };
}