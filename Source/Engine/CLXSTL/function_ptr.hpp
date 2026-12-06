#pragma once
#include <utility>

namespace clxstd
{

    template<typename, typename...>
    class function_ptr;

    template<typename Tag, typename Ret, typename... Args>
    class function_ptr<Ret(Args...), Tag> final
    {
        using function_type = Ret(Args...);
    public:

        constexpr function_ptr() = default;

        constexpr function_ptr(function_type* functionPtr)
            : mFunctionPtr(functionPtr)
        {}

        constexpr Ret operator()(Args... args) const
        {
            return mFunctionPtr(std::forward<Args>(args)...);
        }

        [[nodiscard]] explicit operator bool() const
        {
            return mFunctionPtr != nullptr;
        }

    private:

        function_type* mFunctionPtr = nullptr;
    };
}