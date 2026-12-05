#include "Engine/Precompiled/EnginePCH.hpp"
#include "WinFileWatcher.hpp"
#include <thread>

#ifdef _WIN32

#include <Windows.h>

namespace CLX
{

    eFileWatcherEventType ToFileWatcherEventType(DWORD action)
    {
        switch (action)
        {
        case FILE_ACTION_ADDED:
            return eFileWatcherEventType::Created;
        case FILE_ACTION_REMOVED:
            return eFileWatcherEventType::Deleted;
        case FILE_ACTION_MODIFIED:
            return eFileWatcherEventType::Modified;
        case FILE_ACTION_RENAMED_OLD_NAME:
        case FILE_ACTION_RENAMED_NEW_NAME:
            return eFileWatcherEventType::Renamed;
        default:
            ASSERT(false, "Unknown file watcher event type");
            return eFileWatcherEventType::Modified;
        }
    }

    FileWatcherEvent ToFileWatcherEvent(const FILE_NOTIFY_INFORMATION& notification, const std::filesystem::path& directoryPath)
    {
        return FileWatcherEvent
        {
            .filePath = directoryPath / std::wstring(notification.FileName, notification.FileNameLength / sizeof(WCHAR)),
            .eventType = ToFileWatcherEventType(notification.Action)
        };
    }

    const std::vector<FileWatcherEvent>& WinFileWatcher::GetEvents() const
    {
        return mEvents;
    }

    bool WinFileWatcher::IsEmpty() const
    {
        return mEvents.empty();
    }

    void WinFileWatcher::UpdateBufferedEvents()
    {
        std::scoped_lock lock(mQueueMutex);
        mEvents = std::move(mBufferedEvents);
    }

    void ProcessNotifications(std::span<const std::byte> buffer, DWORD bytesReturned, std::mutex& queueMutex, std::vector<FileWatcherEvent>& eventQueue, const std::filesystem::path& directoryPath)
    {
        const std::byte* current = buffer.data();
        const std::byte* end = buffer.data() + bytesReturned;

        while (current < end)
        {
            const FILE_NOTIFY_INFORMATION* notification = reinterpret_cast<const FILE_NOTIFY_INFORMATION*>(current);
            {
                FileWatcherEvent event = ToFileWatcherEvent(*notification, directoryPath);
                std::scoped_lock lock(queueMutex);
                eventQueue.push_back(event);
            }

            if (notification->NextEntryOffset == 0)
                break;

            current += notification->NextEntryOffset;
        }
    }

    void WinFileWatcher::Listen(const std::filesystem::path& directoryPath)
    {
        mThread = std::jthread([this, directoryPath](std::stop_token stopToken)
            {
                HANDLE directoryHandle = CreateFileW(
                    directoryPath.c_str(),
                    FILE_LIST_DIRECTORY,
                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                    nullptr,
                    OPEN_EXISTING,
                    FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
                    nullptr
                );

                if (directoryHandle == INVALID_HANDLE_VALUE)
                    return;

                HANDLE stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
                HANDLE ioEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);

                if (!stopEvent || !ioEvent)
                {
                    if (stopEvent)
                    {
                        CloseHandle(stopEvent);
                    }
                    if (ioEvent)
                    {
                        CloseHandle(ioEvent);
                    }
                    CloseHandle(directoryHandle);
                    return;
                }

                // Connect jthread cancellation to the Windows event.
                std::stop_callback stopCallback(stopToken, [stopEvent]()
                    {
                        SetEvent(stopEvent);
                    });

                OVERLAPPED overlapped{};
                overlapped.hEvent = ioEvent;

                HANDLE events[] = { stopEvent, ioEvent };

                while (true)
                {
                    ResetEvent(ioEvent);

                    BOOL success = ReadDirectoryChangesW(
                        directoryHandle,
                        mBuffer.data(),
                        static_cast<DWORD>(mBuffer.size()),
                        TRUE,
                        FILE_NOTIFY_CHANGE_FILE_NAME |
                        FILE_NOTIFY_CHANGE_LAST_WRITE,
                        nullptr,
                        &overlapped,
                        nullptr
                    );

                    if (!success && GetLastError() != ERROR_IO_PENDING)
                    {
                        break;
                    }

                    DWORD result = WaitForMultipleObjects(
                        2, events, FALSE, INFINITE
                    );

                    if (result == WAIT_OBJECT_0)
                    {
                        CancelIoEx(directoryHandle, &overlapped);

                        // Wait until the pending operation has completed/cancelled.
                        WaitForSingleObject(ioEvent, INFINITE);

                        break;
                    }

                    if (result == WAIT_OBJECT_0 + 1)
                    {
                        DWORD bytesReturned = 0;

                        if (!GetOverlappedResult(
                            directoryHandle,
                            &overlapped,
                            &bytesReturned,
                            FALSE))
                        {
                            if (GetLastError() == ERROR_OPERATION_ABORTED)
                                break;

                            continue;
                        }

                        ProcessNotifications(mBuffer, bytesReturned, mQueueMutex, mBufferedEvents, directoryPath);
                    }
                    else
                    {
                        break;
                    }
                }

                CloseHandle(ioEvent);
                CloseHandle(stopEvent);
                CloseHandle(directoryHandle);
            });
    }
}

#endif