#pragma once
#include "Engine/Audio/AudioChannelID.hpp"
#include "Engine/Asset/AssetID.hpp"
#include "Engine/Audio/Audio.hpp"

namespace CLX
{

    struct AudioComponent
    {
        AssetID<Audio> audioAsset;
        AudioChannelID channelId = clxstd::invalid_id<AudioChannelID>();
        float volume = 1.0f;
    };

    void RegisterAudioComponent();
}