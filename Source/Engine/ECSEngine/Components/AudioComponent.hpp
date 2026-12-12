#pragma once
#include "Engine/Asset/AssetTypes/AudioAsset.hpp"
#include "Engine/Audio/AudioChannelID.hpp"
#include "Engine/Asset/AssetIDTypes.hpp"
#include "Engine/Audio/Audio.hpp"

namespace CLX
{

    struct AudioComponent
    {
        AssetID<Audio> audioAsset;
        AudioChannelID channelId = InvalidID<AudioChannelID>();
        float volume = 1.0f;
    };

    void RegisterAudioComponent();
}