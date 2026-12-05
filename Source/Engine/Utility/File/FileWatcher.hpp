#pragma once
#include <filesystem>
#include <memory>
#include <vector>
#include <string_view>
#include "Engine/Utility/Assert.hpp"

namespace CLX
{

    enum class eFileWatcherEventType
    {
        Created,
        Modified,
        Deleted,
        Renamed
    };

    [[nodiscard]] constexpr std::string_view EnumToString(eFileWatcherEventType eventType)
    {
        switch (eventType)
        {
        case eFileWatcherEventType::Created:
            return "Created";
        case eFileWatcherEventType::Modified:
            return "Modified";
        case eFileWatcherEventType::Deleted:
            return "Deleted";
        case eFileWatcherEventType::Renamed:
            return "Renamed";
        default:
            ASSERT(false, "Unknown file watcher event type");
            return "Unknown";
        }
    }

    struct FileWatcherEvent
    {
        std::filesystem::path filePath;
        eFileWatcherEventType eventType;
    };

    class FileWatcher
    {
        class Concept;
        template<typename T>
        FileWatcher(T&& obj)
            : mConcept(std::make_unique<Model<T>>(std::forward<T>(obj)))
        {
        }

        explicit FileWatcher(std::unique_ptr<Concept>&& c)
            : mConcept(std::move(c))
        {}

    public:

        template<typename T>
        [[nodiscard]] static FileWatcher Create(T&& obj)
        {
            return FileWatcher(std::forward<T>(obj));
        }

        template<typename T, typename... Args>
        [[nodiscard]] static FileWatcher Create(Args&&... args)
        {
            std::unique_ptr<Concept> c = std::make_unique<Model<T>>(std::forward<Args>(args)...);
            return FileWatcher(std::move(c));
        }

        [[nodiscard]] const std::vector<FileWatcherEvent>& GetEvents() const
        {
            return mConcept->GetEvents();
        }

        [[nodiscard]] bool IsEmpty() const
        {
            return mConcept->IsEmpty();
        }

        void UpdateBufferedEvents()
        {
            mConcept->UpdateBufferedEvents();
        }

        void Listen(const std::filesystem::path& directoryPath)
        {
            mConcept->Listen(directoryPath);
        }

    private:

        class Concept
        {
        public:
            virtual ~Concept() = default;
            virtual const std::vector<FileWatcherEvent>& GetEvents() const = 0;
            virtual bool IsEmpty() const = 0;
            virtual void UpdateBufferedEvents() = 0;
            virtual void Listen(const std::filesystem::path& directoryPath) = 0;
        };

        template<typename T>
        class Model : public Concept
        {
        public:
            Model(const T& obj)
                : mObj(obj)
            {}

            Model(T&& obj)
                : mObj(std::move(obj))
            {}

            template<typename... Args>
            Model(Args&&... args)
                : mObj(std::forward<Args>(args)...)
            {}

            const std::vector<FileWatcherEvent>& GetEvents() const override
            {
                return mObj.GetEvents();
            }

            bool IsEmpty() const override
            {
                return mObj.IsEmpty();
            }

            void UpdateBufferedEvents() override
            {
                mObj.UpdateBufferedEvents();
            }

            void Listen(const std::filesystem::path& directoryPath) override
            {
                mObj.Listen(directoryPath);
            }

        private:
            T mObj;
        };

    private:

        std::unique_ptr<Concept> mConcept;
    };
}