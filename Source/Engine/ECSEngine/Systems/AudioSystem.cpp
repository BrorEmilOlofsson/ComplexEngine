#include "Engine/Precompiled/EnginePch.hpp"
#include "AudioSystem.hpp"
#include "Engine/ECS/ECS.hpp"
#include "Engine/ECSEngine/Components/AudioComponent.hpp"
#include "Engine/Utility/Camera.hpp"
#include "Engine/Math/RotationMath.hpp"
#include "Engine/ECSEngine/Utility/ECSUtilityFunctions.hpp"
#include "Engine/Audio/AudioManager.hpp"
#include "Engine/ECSEngine/Components/CameraComponent.hpp"
#include "Engine/Utility/BlackboardKeys.hpp"
#include "Engine/Asset/AssetManager.hpp"

namespace CLX
{

    void UpdateAudio(ECS& ecs, AudioManager& audioManager, AssetManager& assetManager)
    {
        Camera camera;

        ecs.ForEach([&camera](CameraComponent& cameraComponent)
            {
                camera = cameraComponent.camera;
            }
        );

        ecs.ForEach([&ecs, &camera, &audioManager, &assetManager](EntityID entityID, AudioComponent& audioComponent)
            {
                audioComponent;
                Transform entityTransform = GetEntityWorldTransform(ecs, entityID);

                Transform cameraSpaceTransform = ToLocalSpace(entityTransform, camera.GetTransform());

                if (audioComponent.channelId == clxstd::invalid_id<AudioChannelID>())
                {
                    auto audioOpt = assetManager.GetAsset(audioComponent.audioAsset);
                    if (audioOpt.has_value())
                    {
                        audioComponent.channelId = audioManager.Play(audioOpt.value(), audioComponent.volume, cameraSpaceTransform.GetPosition());
                    }
                }

                audioManager.SetChannelPosition(audioComponent.channelId, cameraSpaceTransform.GetPosition());
            }
        );
    }

    void AudioSystem::Update(ECS& ecs, const float, const Blackboard& blackboard)
    {
        AudioManager& audioManager = blackboard.Get<Key_AudioManager>();
        AssetManager& assetManager = blackboard.Get<Key_AssetManager>();
        UpdateAudio(ecs, audioManager, assetManager);
    }

}