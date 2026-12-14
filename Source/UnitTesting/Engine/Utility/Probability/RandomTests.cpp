#include <External/Catch2/catch_amalgamated.hpp>
#include "Engine/CLXSTL/random.hpp"
#include <print>
#include <algorithm>
#include <unordered_set>

#include "Engine/Utility/PrintStruct.hpp"
#include "Engine/CLXSTL/utility.hpp"

using namespace clxstd;

TEST_CASE("GetRandomNumber (int, int)")
{
    auto randomEngine = create_default_random_engine();
    int i = get_random_number(5, 10, randomEngine);
    REQUIRE(i >= 5);
    REQUIRE(i <= 10);
}

TEST_CASE("GetRandomNumber (float, float)")
{
    auto randomEngine = create_default_random_engine();
    const float f = get_random_number(5.0f, 10.0f, randomEngine);
    REQUIRE(f >= 5.0f);
    REQUIRE(f <= 10.0f);
}

TEST_CASE("GetRandomBool")
{
    auto randomEngine = create_default_random_engine();
    const bool b = get_random_bool(randomEngine);
    REQUIRE((b == true || b == false));
}

TEST_CASE("GetRandomNumber (Bounds<int>)")
{
    auto randomEngine = create_default_random_engine();
    const clxstd::bounds<int> bounds = clxstd::bounds<int>::from_min_and_max(5, 10);
    const int i = get_random_number(bounds, randomEngine);
    REQUIRE(i >= 5);
    REQUIRE(i <= 10);
}

TEST_CASE("GetRandomNumber (Bounds<float>)")
{
    auto randomEngine = create_default_random_engine();
    const clxstd::bounds<float> bounds = clxstd::bounds<float>::from_min_and_max(5.0f, 10.0f);
    const float f = get_random_number(bounds, randomEngine);
    REQUIRE(f >= 5.0f);
    REQUIRE(f <= 10.0f);
}

TEST_CASE("GetRandomIndex (std::vector<int>)")
{
    auto engine = create_default_random_engine();
    const std::vector<int> vec = { 1, 2, 3, 4, 5 };
    const size_t i = get_random_index(vec, engine);
    REQUIRE((i >= 0 && i <= 4));
}

TEST_CASE("GetRandomIndex (std::map<int, int>)")
{
    auto engine = create_default_random_engine();
    const std::map<int, int> map = { { 1, 1 },{ 2, 2 },{ 3, 3 },{ 4, 4 },{ 5, 5 } };
    const size_t i = get_random_index(map, engine);
    REQUIRE((i >= 0 && i <= 4));
}

TEST_CASE("GetRandomValue (std::vector<int>)")
{
    auto&& engine = create_default_random_engine();
    const std::vector<int> vec = { 1, 2, 3, 4, 5 };
    const int i = get_random_value(vec, engine);
    REQUIRE((i == 1 || i == 2 || i == 3 || i == 4 || i == 5));
}

TEST_CASE("GetRandomValue (std::set<int>)")
{
    auto engine = create_default_random_engine();
    const std::set<int> set = { 1, 2, 3, 4, 5 };
    const int i = get_random_value(set, engine);
    REQUIRE((i >= 1 && i <= 5));
}

TEST_CASE("GetRandomValue (std::map<int, int>)")
{
    auto engine = create_default_random_engine();
    const std::map<int, int> map = { { 1, 1 },{ 2, 2 },{ 3, 3 },{ 4, 4 },{ 5, 5 } };
    const std::pair<const int, int> i = get_random_value(map, engine);
    REQUIRE((i.first >= 1 && i.first <= 5));
    REQUIRE((i.second >= 1 && i.second <= 5));
}

TEST_CASE("GetRandomValue (std::vector<int>, filtered)")
{
    auto engine = create_default_random_engine();

    std::vector<int> vec = { 1, 2, 3, 4, 5 };

    const int result = get_random_value(vec, clxstd::is_even, engine);
    REQUIRE((result == 2 || result == 4));
}

TEST_CASE("GetRandomValue (std::vector<int>, WeightRange)")
{
    auto engine = create_default_random_engine();
    {
        const std::vector<int> vec = { 1, 2, 3, 4, 5 };
        const std::vector<long> weights = { 1, 2, 3, 4, 5 };
        const int& i = get_random_value(vec, weights, engine);
        REQUIRE((i >= 1 && i <= 5));
        REQUIRE((&i == &vec[0] || &i == &vec[1] || &i == &vec[2] || &i == &vec[3] || &i == &vec[4]));
    }
    {
        const std::vector<int> vec = { 1, 2, 3, 4, 5 };
        const std::vector<long> weights = { 0, 0, 0, 0, 1 };
        const int& i = get_random_value(vec, weights, engine);
        REQUIRE(i == 5);
        REQUIRE(&i == &vec[4]);
    }
}

TEST_CASE("GetRandomValue (OutcomeTable)")
{
    outcome_table_uint<std::string_view> table;
    table.insert("Emil", 500);
    table.insert("Emil 2", 500);
    table.insert("Emil 3", 500);
    const std::string_view s = get_random_value(table, create_default_random_engine());
    REQUIRE((s == "Emil" || s == "Emil 2" || s == "Emil 3"));
}

TEST_CASE("GetRandomValueAndRemove (std::vector<int>)")
{
    std::vector<int> values = { 1, 2, 3, 4, 5 };
    auto engine = create_default_random_engine();
    const int value = get_random_value_and_remove(values, engine);
    REQUIRE((value >= 1 && value <= 5));
    REQUIRE(std::find(values.begin(), values.end(), value) == values.end());
    std::vector<int> sortedValues = values;
    std::ranges::sort(sortedValues, std::less{});
    REQUIRE(values == sortedValues);
}

TEST_CASE("GetRandomValueAndRemove (std::set<int>)")
{
    std::set<int> values = { 1, 2, 3, 4, 5 };
    auto engine = create_default_random_engine();
    const int value = get_random_value_and_remove(values, engine);
    REQUIRE((value >= 1 && value <= 5));
    REQUIRE(std::find(values.begin(), values.end(), value) == values.end());
}

TEST_CASE("GetRandomList (std::vector<int>)")
{
    std::vector<int> values = { 1, 2, 3, 4, 5 };
    auto engine = create_default_random_engine();
    const std::vector<int> randomValues = get_random_list(std::move(values), 3, engine);
    REQUIRE(randomValues.size() == 3);
    for (const int value : randomValues)
    {
        REQUIRE((value >= 1 && value <= 5));
    }
}

TEST_CASE("GetRandomList (std::set<int>)")
{
    std::set<int> values = { 1, 2, 3, 4, 5 };
    auto engine = create_default_random_engine();
    const std::vector<int> randomValues = get_random_list(std::move(values), 3, engine);
    REQUIRE(randomValues.size() == 3);
    for (const int value : randomValues)
    {
        REQUIRE((value >= 1 && value <= 5));
    }
}

TEST_CASE("GetRandomUniqueList && (std::vector<int>)")
{
    std::vector<int> values = { 1, 2, 3, 4, 5 };
    auto engine = create_default_random_engine();
    const std::vector<int> uniqueValues = get_random_unique_list(std::move(values), 3, engine);

    REQUIRE(uniqueValues.size() == 3);
    for (const int value : uniqueValues)
    {
        REQUIRE((value >= 1 && value <= 5));
    }
    std::unordered_set<int> uniqueValuesSet(std::ranges::begin(uniqueValues), std::ranges::end(uniqueValues));
    REQUIRE(uniqueValuesSet.size() == 3);
}

TEST_CASE("GetRandomUniqueList && (std::set<int>)")
{
    std::set<int> values = { 1, 2, 3, 4, 5 };
    auto engine = create_default_random_engine();
    const std::vector<int> uniqueValues = get_random_unique_list(std::move(values), 3, engine);

    REQUIRE(uniqueValues.size() == 3);
    for (const int value : uniqueValues)
    {
        REQUIRE((value >= 1 && value <= 5));
    }
    std::unordered_set<int> uniqueValuesSet(std::ranges::begin(uniqueValues), std::ranges::end(uniqueValues));
    REQUIRE(uniqueValuesSet.size() == 3);
}


TEST_CASE("GetRandomUniqueList const & (std::vector<int>)")
{
    const std::vector<int> values = { 1, 2, 3, 4, 5 };
    auto engine = create_default_random_engine();
    const std::vector<int> uniqueValues = get_random_unique_list(values, 3, engine);

    REQUIRE(uniqueValues.size() == 3);
    for (const int value : uniqueValues)
    {
        REQUIRE((value >= 1 && value <= 5));
    }
    std::unordered_set<int> uniqueValuesSet(std::ranges::begin(uniqueValues), std::ranges::end(uniqueValues));
    REQUIRE(uniqueValuesSet.size() == 3);
}

TEST_CASE("GetRandomUniqueList const & (std::set<int>)")
{
    const std::set<int> values = { 1, 2, 3, 4, 5 };
    auto engine = create_default_random_engine();
    const std::vector<int> uniqueValues = get_random_unique_list(values, 3, engine);

    REQUIRE(uniqueValues.size() == 3);
    for (const int value : uniqueValues)
    {
        REQUIRE((value >= 1 && value <= 5));
    }

    std::unordered_set<int> uniqueValuesSet(std::ranges::begin(uniqueValues), std::ranges::end(uniqueValues));
    REQUIRE(uniqueValuesSet.size() == 3);
}


TEST_CASE("XorShift")
{
    xor_shift_32 state;

    const int value = get_random_number(1, 2, state);
    REQUIRE((value == 1 || value == 2));
}