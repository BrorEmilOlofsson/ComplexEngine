#pragma once
#include <cstdint>
#include <concepts>
#include <type_traits>

namespace clxstd
{

	template<typename... Ts>
	struct type_list
	{
        constexpr static std::size_t Size = sizeof...(Ts);

		template<std::size_t SplitIndex>
		struct split
		{
			template<std::size_t Find, std::size_t I, typename T, typename... Args>
			struct split_right_impl;

			template<std::size_t Find, std::size_t I, typename T>
			struct split_right_impl<Find, I, T>
			{
				using type_list = std::conditional_t<I == Find, type_list<T>, type_list<>>;
			};

			template<std::size_t Find, std::size_t I, typename T, typename... Args>
			struct split_right_impl
			{
				using type_list = std::conditional_t<I == Find, type_list<T, Args...>, split_right_impl<Find, I + 1, Args...>>;
			};

			using right = typename split_right_impl<SplitIndex, 0, Ts...>::type_list;
		};
	};


	template<typename T, typename... Types>
	struct type_list_index
	{
		static constexpr std::size_t value = []() constexpr
			{
				std::size_t index = 0;
				((std::same_as<T, Types> ? true : (++index, false)) || ...);
				return index;
			}();
	};
}