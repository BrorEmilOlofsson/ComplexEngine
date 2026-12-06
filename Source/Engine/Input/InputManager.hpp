#pragma once
#include <memory>
#include <type_traits>
#include <vector>
#include "InputKey.hpp"
#include <unordered_map>
#include <vector>
#include "Engine/Input/InputState.hpp"

namespace CLX
{
    enum class eInputTriggerType
    {
        Pressed,
        Released,
        Held
    };

    class InputTrigger
    {
    public:
        eInputKey key = eInputKey::A;
        eInputTriggerType triggerType = eInputTriggerType::Pressed;
    };

    [[nodiscard]] constexpr bool operator==(const InputTrigger& a, const InputTrigger& b) noexcept
    {
        return a.key == b.key && a.triggerType == b.triggerType;
    }
}

template<>
struct clxstd::enum_count<CLX::eInputTriggerType> : std::integral_constant<std::size_t, 3> {};

template<>
struct std::hash<CLX::InputTrigger>
{
    std::size_t operator()(const CLX::InputTrigger& inputTrigger) const
    {
        return static_cast<std::underlying_type_t<CLX::eInputTriggerType>>(inputTrigger.triggerType) +
            static_cast<std::underlying_type_t<CLX::eInputKey>>(inputTrigger.key) * clxstd::enum_count<CLX::eInputTriggerType>::value;
    }
};

namespace CLX
{

    class InputResponse
    {
    public:

        InputResponse() = default;

        bool IsTriggered() const
        {
            return mIsTriggered;
        }

        void SetIsTriggered(bool isTriggered)
        {
            mIsTriggered = isTriggered;
        }

    private:

        bool mIsTriggered = false;
    };


    class InputResponseHandle
    {
    public:

        InputResponseHandle() = default;

        explicit InputResponseHandle(std::shared_ptr<InputResponse> response)
            : mInputResponse(response)
        {}


        [[nodiscard]] operator bool() const
        {
            return !mInputResponse.expired() && mInputResponse.lock()->IsTriggered();
        }

    private:

        std::weak_ptr<InputResponse> mInputResponse;
    };



    class InputManager final
    {
    public:

        InputManager() = default;



        void Update(const InputState& inputState);

        InputResponseHandle CreateInputResponse(eInputKey key, eInputTriggerType triggerType);

    private:

        std::unordered_map<InputTrigger, std::vector<std::shared_ptr<InputResponse>>> mInputResponses;
    };
}