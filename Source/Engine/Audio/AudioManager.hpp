#pragma once
#include <unordered_map>
#include <filesystem>
#include <optional>

#include <fmod/core/fmod.h>
#include <fmod/studio/fmod_studio.h>

#include "Engine/Math/Point3.hpp"
#include "Engine/Asset/AssetTypes/AudioAsset.hpp"
#include "Engine/Audio/AudioChannelID.hpp"

namespace CLX
{
    class AudioManager
    {
        AudioManager(FMOD_STUDIO_SYSTEM* studioSystem, FMOD_SYSTEM* coreSystem);
    public:

        static AudioManager Create();

        AudioChannelID Play(AudioAssetHandle handle, float volume = 1.0f, const Point3f& position = Point3f::Zero());

        void Update();

        void SetChannelPosition(AudioChannelID channelId, const Point3f& position);
        void SetChannelVolume(AudioChannelID channelId, float volume);
        void SetChannelPaused(AudioChannelID channelId, bool paused);

        std::optional<Audio> LoadAudio(const std::filesystem::path& path);

    private:

        FMOD_STUDIO_SYSTEM* mFMODStudioSystem = nullptr;
        FMOD_SYSTEM* mFMODSystem = nullptr;
        std::unordered_map<std::filesystem::path, FMOD_SOUND*> mSounds;
        std::unordered_map<AudioChannelID, FMOD_CHANNEL*> mChannels;
        uint32_t mNextChannelID = 0;
    };
}
