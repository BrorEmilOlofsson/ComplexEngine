#include "Engine/CLXSTL/outcome_table.hpp"
#include <External/Catch2/catch_amalgamated.hpp>

using namespace clxstd;

TEST_CASE("OutcomeTable::GetOutcome")
{
	outcome_table_uint<std::string_view> table;

	table.insert("Emil", 500);
	table.insert("Emil 2", 500);
	table.insert("Emil 3", 500);

    std::vector<std::string_view> expectedValues = { "Emil", "Emil 2", "Emil 3" };
    std::vector<uint32_t> expectedWeights = { 500, 500, 500 };

    REQUIRE(std::equal(table.values().begin(), table.values().end(), expectedValues.begin()));
    REQUIRE(std::equal(table.weights().begin(), table.weights().end(), expectedWeights.begin()));
}

TEST_CASE("OutcomeTable::Count")
{
	outcome_table_uint<std::string_view> table;
	REQUIRE(table.count() == 0);
	table.insert("Emil", 500);
	REQUIRE(table.count() == 1);
	table.insert("Emil 2", 400);
	REQUIRE(table.count() == 2);
	table.insert("Emil 3", 300);
	REQUIRE(table.count() == 3);
}

TEST_CASE("OutcomeTable::Erase")
{
	outcome_table_uint<std::string_view> table;

	table.insert("Emil", 500);
	table.insert("Emil 2", 400);
	table.insert("Emil 3", 300);

	REQUIRE(table.outcomes() == std::unordered_map<std::string_view, uint32_t>{{"Emil", 500}, { "Emil 2", 400 }, { "Emil 3", 300 }});

    table.erase("Emil 2");
	
    REQUIRE(table.outcomes() == std::unordered_map<std::string_view, uint32_t>{{"Emil", 500}, { "Emil 3", 300 }});
	REQUIRE(table.count() == 2);
}

TEST_CASE("OutcomeTable::Clear")
{
    outcome_table_uint<std::string_view> table;
    table.insert("Emil", 500);
    table.insert("Emil 2", 400);
    table.insert("Emil 3", 300);
	REQUIRE(table.count() == 3);
    table.clear();
    REQUIRE(table.count() == 0);
}