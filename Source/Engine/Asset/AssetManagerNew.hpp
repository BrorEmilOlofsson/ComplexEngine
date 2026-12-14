#pragma once
#include <memory>
#include <unordered_map>
#include <utility>
#include <typeindex>
#include <optional>
#include <filesystem>
#include <type_traits>
#include <string>
#include "Engine/CLXSTL/sparse_map.hpp"
#include "Engine/Asset/AssetID.hpp"
#include "Engine/Asset/AssetExtensions.hpp"
#include "Engine/Asset/AssetPath.hpp"

namespace CLX
{

    class AssetStorage
    {
    public:

        template<typename T>
        [[nodiscard]] static AssetStorage Create()
        {
            std::unique_ptr<Concept> c = std::make_unique<Model<T>>();
            return AssetStorage(std::move(c), std::type_index(typeid(T)));
        }

        template<typename T>
        void AssertCorrectType()
        {
            ASSERT(mTypeIndex == std::type_index(typeid(T)), "AssetStorage type mismatch");
        }

        template<typename T>
        AssetID<T>& Store(GenericAssetID id)
        {
            AssertCorrectType<T>();
            return Store(id, T{});
        }

        //template<typename T>
        //AssetNew<T>& Store(AssetID id, const T& object)
        //{
        //    return mConcept->Add(id, &object);
        //}

        template<typename T>
        T& Store(GenericAssetID id, T&& object)
        {
            AssertCorrectType<T>();
            void* defaultValue = &object;
            void* assetPtr = mConcept->AddMoved(id, defaultValue);
            return *reinterpret_cast<T*>(assetPtr);
        }

        void Remove(GenericAssetID id)
        {
            mConcept->Remove(id);
        }

        [[nodiscard]] bool Contains(GenericAssetID id) const
        {
            return mConcept->Get(id) != nullptr;
        }

        template<typename T>
        [[nodiscard]] std::optional<std::reference_wrapper<T>> Get(GenericAssetID id)
        {
            AssertCorrectType<T>();
            void* assetPtr = mConcept->Get(id);
            if (!assetPtr)
            {
                return std::nullopt;
            }
            T& asset = *reinterpret_cast<T*>(assetPtr);
            return asset;
        }


        template<typename T>
        class AssetStorageView
        {
        public:

            AssetStorageView(clxstd::sparse_map<GenericAssetID, T>* map)
                : mMap(map)
            {}

            auto begin() const
            {
                return mMap->begin();
            }

            auto end() const
            {
                return mMap->end();
            }

        private:

            clxstd::sparse_map<GenericAssetID, T>* mMap = nullptr;

        };

        template<typename T>
        [[nodiscard]] AssetStorageView<T> View()
        {
            AssertCorrectType<T>();
            void* mapPtr = mConcept->GetRangePtr();
            return AssetStorageView<T>(reinterpret_cast<clxstd::sparse_map<GenericAssetID, T>*>(mapPtr));
        }
    private:

        class Concept
        {
        public:

            virtual ~Concept() = default;

            virtual void* AddMoved(GenericAssetID id, void* object) = 0;
            virtual void Remove(GenericAssetID id) = 0;
            virtual void* Get(GenericAssetID id) = 0;
            virtual const void* Get(GenericAssetID id) const = 0;
            virtual void* GetRangePtr() = 0;
        };

        template<typename T>
        class Model : public Concept
        {
        public:

            constexpr Model() = default;

            void* AddMoved(GenericAssetID id, void* object) override
            {
                T* obj = reinterpret_cast<T*>(object);
                return &mObjects.insert(id, std::move(*obj));
            }

            void Remove(GenericAssetID id) override
            {
                mObjects.erase(id);
            }

            void* Get(GenericAssetID id) override
            {
                if (auto f = mObjects.lookup(id))
                {
                    T& value = f.value();
                    return &value;
                }
                return nullptr;
            }

            const void* Get(GenericAssetID id) const override
            {
                if (auto f = mObjects.lookup(id))
                {
                    const T& value = f.value();
                    return &value;
                }
                return nullptr;
            }

            void* GetRangePtr() override
            {
                return &mObjects;
            }


        private:

            struct IDTransformer
            {
                size_t operator()(const GenericAssetID& id) const
                {
                    return id.value;
                }
            };

            clxstd::sparse_map<GenericAssetID, T, IDTransformer> mObjects;
        };

    private:
        explicit AssetStorage(std::unique_ptr<Concept> c, std::type_index typeIndex)
            : mConcept(std::move(c))
            , mTypeIndex(typeIndex)
        {}
    private:


        std::unique_ptr<Concept> mConcept;
        std::type_index mTypeIndex = std::type_index(typeid(void));
    };

    class AssetManagerNew
    {
    public:

        AssetManagerNew() = default;

        template<typename T>
        AssetID<T> StoreAsset(const AssetPath& path, T&& asset)
        {
            const std::filesystem::path& p = path.GetPath();
            if (mAssetPathToIDMap.contains(p))
            {
                throw std::runtime_error("Asset path already exists");
            }
            auto& storage = GetOrCreateAssetStorage<T>();
            GenericAssetID id = mNextAssetID;
            mNextAssetID++;
            storage.Store<T>(id, std::forward<T>(asset));
            mAssetPathToIDMap[p] = id;
            mAssetIDToPathMap[id] = p;
            return ToAssetID<T>(id);
        }

        template<typename T>
        AssetID<T> StoreAsset(const AssetPath& path, T&& asset, std::string name)
        {
            const std::filesystem::path& p = path.GetPath();
            const bool multi = mAssetPathToIDMap.contains(p);
            if (multi)
            {
                if (mAssetPathToIDMap2.contains(p) && mAssetPathToIDMap2.at(p).contains(name))
                {
                    throw std::runtime_error("Asset path already exists");
                }
            }
            auto& storage = GetOrCreateAssetStorage<T>();
            GenericAssetID id = mNextAssetID;
            mNextAssetID++;
            storage.Store<T>(id, std::forward<T>(asset));
            mAssetIDToPathMap[id] = p;
            if (multi)
            {
                mAssetPathToIDMap2[p][std::move(name)] = id;
            }
            else
            {
                mAssetPathToIDMap[p] = id;
            }
            return ToAssetID<T>(id);
        }


        template<typename T>
        [[nodiscard]] std::optional<std::reference_wrapper<T>> GetAsset(AssetID<T> id)
        {
            const auto typeId = std::type_index(typeid(T));
            auto it = mAssetStorages.find(typeId);
            if (it == mAssetStorages.end())
            {
                return std::nullopt;
            }
            GenericAssetID genericId = ToGenericAssetID(id);
            return it->second.Get<T>(genericId);
        }

        template<typename T>
        [[nodiscard]] AssetStorage& GetAssets()
        {
            return GetAssetStorage<T>();
        }

        template<typename T>
        [[nodiscard]] AssetID<T> GetAssetIDFromPath(const AssetPath& path) const
        {
            auto it = mAssetPathToIDMap.find(path.GetPath());
            if (it != mAssetPathToIDMap.end())
            {
                return ToAssetID<T>(it->second);
            }
            return clxstd::invalid_id<AssetID<T>>();
        }

        [[nodiscard]] GenericAssetID GetAssetIDFromPath(const AssetPath& path) const
        {
            auto it = mAssetPathToIDMap.find(path.GetPath());
            if (it != mAssetPathToIDMap.end())
            {
                return it->second;
            }
            return InvalidAssetID;
        }

        template<typename T>
        [[nodiscard]] std::optional<AssetPath> GetPathFromID(AssetID<T> id) const
        {
            auto it = mAssetIDToPathMap.find(ToGenericAssetID(id));
            if (it != mAssetIDToPathMap.end())
            {
                return AssetPath::FromPath(it->second);
            }
            return std::nullopt;
        }

        template<typename T, typename... Args>
        AssetID<T> CreateAsset(const AssetPath& path, Args&&... args)
        {
            AssetID id = StoreAsset<T>(path, T{ std::forward<Args>(args)... });
            SaveAsset<T>(id, path);
            return id;
        }

        template<typename T> requires std::same_as<T, class Scene>
        void SaveAsset(AssetID<T> id, const AssetPath& path)
        {
            auto asset = GetAsset<T>(id);
            if (!asset)
            {
                throw std::runtime_error("Asset not found");
            }

            if (path.GetPath().extension() != AssetExtensions::Scene)
            {
                throw std::invalid_argument("Invalid scene file extension: " + path.GetPath().extension().string());
            }


            if (std::filesystem::exists(path.GetPath()))
            {
                //
            }

            std::ofstream file(path.GetPath(), std::ios::out);

            if (!file.is_open())
            {
                throw std::runtime_error("Failed to create scene file at path: " + path.GetPath().string());
            }

            file << "{}";
            file.close();

            //LoadAsset(path);
            //return GetScene(path);

        }

        template<typename T>
        void RemoveInternal(AssetID<T> id, AssetStorage& storage)
        {
            storage.Remove(id);
            auto pathIt = mAssetIDToPathMap.find(id);
            if (pathIt != mAssetIDToPathMap.end())
            {
                const std::filesystem::path path = pathIt->second;
                mAssetIDToPathMap.erase(pathIt);
                mAssetPathToIDMap.erase(path);
            }
        }

        template<typename T>
        void RemoveAsset(AssetID<T> id)
        {
            auto it = mAssetIDToPathMap.find(id);
            if (it != mAssetIDToPathMap.end())
            {
                RemoveInternal(id, GetAssetStorage<T>());
            }
        }

        template<typename T>
        void RemoveAsset(const std::filesystem::path& path)
        {
            AssetID id = GetAssetIDFromPath(path);
            RemoveAsset<T>(id);
        }

        //template<typename T>
        //void RemoveAsset(AssetID<T> id)
        //{
        //    auto storageIt = std::ranges::find_if(mAssetStorages, [id](const auto& pair)
        //        {
        //            return pair.second.Contains(id);
        //        });

        //    if (storageIt != mAssetStorages.end())
        //    {
        //        RemoveInternal(id, storageIt->second);
        //    }
        //}

        //void RemoveAsset(const std::filesystem::path& path)
        //{
        //    AssetID id = GetAssetIDFromPath(path);
        //    RemoveAsset(id);
        //}

        void RenameAsset(const AssetPath& oldPath, const AssetPath& newPath)
        {
            if (oldPath.GetPath().extension() != newPath.GetPath().extension())
            {
                throw std::invalid_argument("Cannot rename asset with different extension");
            }

            GenericAssetID id = GetAssetIDFromPath(oldPath);
            if (id != InvalidAssetID)
            {
                mAssetIDToPathMap[id] = newPath.GetPath();
                mAssetPathToIDMap.erase(oldPath.GetPath());
                mAssetPathToIDMap[newPath.GetPath()] = id;
            }
        }

    private:

        template<typename T>
        [[nodiscard]] AssetStorage& GetAssetStorage()
        {
            const auto typeId = std::type_index(typeid(T));
            auto it = mAssetStorages.find(typeId);
            return it->second;
        }

        template<typename T>
        [[nodiscard]] AssetStorage& GetOrCreateAssetStorage()
        {
            const auto typeId = std::type_index(typeid(T));
            auto it = mAssetStorages.find(typeId);
            if (it == mAssetStorages.end())
            {
                auto storage = AssetStorage::Create<T>();
                auto result = mAssetStorages.emplace(typeId, std::move(storage));
                return result.first->second;
            }
            return it->second;
        }

    private:

        std::unordered_map<std::type_index, AssetStorage> mAssetStorages;
        GenericAssetID mNextAssetID = GenericAssetID{ 0 };
        std::unordered_map<std::filesystem::path, GenericAssetID> mAssetPathToIDMap;
        std::unordered_map<std::filesystem::path, std::unordered_map<std::string, GenericAssetID>> mAssetPathToIDMap2;
        std::unordered_map<GenericAssetID, std::filesystem::path> mAssetIDToPathMap;

    };
}