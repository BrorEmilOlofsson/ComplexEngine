#pragma once
#include "Engine/CLXSTL/type_list.hpp"
#include "Engine/Reflection/Reflection.hpp"
#include "Game/ECS/GameComponents.hpp"

#include "Game/ECS/Systems/DuckMovementSystem.hpp"

namespace CLX
{
    constexpr clxstd::type_list<DuckMovementSystem> GameSystemTypeList{};

    struct ECSGameSystemRegistration
    {
        ECSGameSystemRegistration()
        {
            [] <typename... Systems>(clxstd::type_list<Systems...>)
            {
                ((TypeRegistration::RegisterSystem<Systems>()), ...);
            }(GameSystemTypeList);

            RegisterGameComponents();
        }
    };

    inline ECSGameSystemRegistration gameSystemRegistration;
}