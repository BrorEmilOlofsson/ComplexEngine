#pragma once

namespace clxstd
{
	template<typename... Ts>
	class visitor final : public Ts...
	{
	public:
		using Ts::operator()...;
	};
}
