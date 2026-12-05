#pragma once
#include <filesystem>
#include <array>
#include <cstddef>
#include <mutex>
#include <thread>
#include <functional>
#include <vector>
#include "Engine/Utility/File/FileWatcher.hpp"

#ifdef _WIN32

namespace CLX
{

    class WinFileWatcher
    {
    public:

        WinFileWatcher() = default;

        [[nodiscard]] const std::vector<FileWatcherEvent>& GetEvents() const;
        [[nodiscard]] bool IsEmpty() const;
        void UpdateBufferedEvents();
        void Listen(const std::filesystem::path& directoryPath);

    private:

        std::vector<FileWatcherEvent> mEvents;
        std::vector<FileWatcherEvent> mBufferedEvents;
        std::array<std::byte, 1024> mBuffer{};
        std::jthread mThread;
        mutable std::mutex mQueueMutex;
    };

}

#endif