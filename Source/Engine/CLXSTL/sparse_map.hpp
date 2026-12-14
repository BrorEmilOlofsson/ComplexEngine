#pragma once
#include <type_traits>
#include <limits>
#include <vector>
#include <cstdint>
#include <utility>
#include <optional>
#include "assert.hpp"
#include <concepts>

namespace clxstd
{

    class sparse_map_sentinel final
    {};

    template<typename SparsemapType, typename ObjectIndexType>
    class sparse_map_iterator final
    {
    public:

        using object_type = typename SparsemapType::value_type;
        using value_type = std::pair<ObjectIndexType, object_type&>;
        using difference_type = std::ptrdiff_t;

        constexpr sparse_map_iterator() = default;
        constexpr sparse_map_iterator(size_t currentIndex, SparsemapType* sparseMap)
            : mCurrentIndex(currentIndex)
            , mSparsemap(sparseMap)
        {}

        [[nodiscard]] constexpr value_type operator*() const
        {
            return { mSparsemap->mArrayIndexToObjectIndex[mCurrentIndex], mSparsemap->mObjects[mCurrentIndex] };
        }

        constexpr sparse_map_iterator& operator++()
        {
            ++mCurrentIndex;
            return *this;
        }

        [[nodiscard]] constexpr sparse_map_iterator operator++(int)
        {
            auto temp = *this;
            ++(*this);
            return temp;
        }

        [[nodiscard]] constexpr bool operator==(const sparse_map_iterator& other) const
        {
            return mCurrentIndex == other.mCurrentIndex && mSparsemap == other.mSparsemap;
        }

        [[nodiscard]] constexpr bool operator==(const sparse_map_sentinel&) const
        {
            return mCurrentIndex >= mSparsemap->size();
        }

    private:

        SparsemapType* mSparsemap = nullptr;
        size_t mCurrentIndex = 0;
    };

    template<typename SparsemapType, typename ObjectIndexType>
    class sparse_map_const_iterator final
    {
    public:

        using object_type = typename SparsemapType::value_type;
        using value_type = std::pair<ObjectIndexType, const object_type&>;
        using difference_type = std::ptrdiff_t;

        constexpr sparse_map_const_iterator() = default;
        constexpr sparse_map_const_iterator(size_t currentIndex, const SparsemapType* sparseMap)
            : mSparsemap(sparseMap)
            , mCurrentIndex(currentIndex)
        {}

        [[nodiscard]] constexpr value_type operator*() const
        {
            return { mSparsemap->mArrayIndexToObjectIndex[mCurrentIndex], mSparsemap->mObjects[mCurrentIndex] };
        }

        constexpr sparse_map_const_iterator& operator++()
        {
            ++mCurrentIndex;
            return *this;
        }

        [[nodiscard]] constexpr sparse_map_const_iterator operator++(int)
        {
            auto temp = *this;
            ++(*this);
            return temp;
        }

        [[nodiscard]] constexpr bool operator==(const sparse_map_const_iterator& other) const
        {
            return mCurrentIndex == other.mCurrentIndex && mSparsemap == other.mSparsemap;
        }

        [[nodiscard]] constexpr bool operator==(const sparse_map_sentinel&) const
        {
            return mCurrentIndex >= mSparsemap->size();
        }

    private:

        const SparsemapType* mSparsemap = nullptr;
        size_t mCurrentIndex = 0;
    };


    struct sparse_map_default_object_index_transform_func final
    {
        template<typename T>
        [[nodiscard]] constexpr std::size_t operator()(T index) const noexcept
        {
            return static_cast<std::size_t>(index);
        }
    };

    template<typename KeyType, typename TransformFunc>
    concept sparse_map_key_concept = requires (KeyType index, TransformFunc transformFunc)
    {
        { transformFunc(index) } -> std::convertible_to<std::size_t>;
    };

    template<typename KeyType, typename ValueType, typename ObjectIndexTransformFunc = sparse_map_default_object_index_transform_func> requires sparse_map_key_concept<KeyType, ObjectIndexTransformFunc>
    class sparse_map final
    {
    public:

        using object_index_type = KeyType;
        using array_index_type = uint32_t;
        using value_type = ValueType;
        using object_index_transform_func = ObjectIndexTransformFunc;
        using iterator = sparse_map_iterator<sparse_map<object_index_type, value_type, object_index_transform_func>, object_index_type>;
        using const_iterator = sparse_map_const_iterator<sparse_map<object_index_type, value_type, object_index_transform_func>, object_index_type>;
        using sentinel = sparse_map_sentinel;

        friend class iterator;
        friend class const_iterator;

        static constexpr array_index_type InvalidArrayIndex = std::numeric_limits<array_index_type>::max();

        template<typename... Args>
        constexpr ValueType& insert(const object_index_type index, Args&&... args)
        {
            const auto objectIndex = to_object_index(index);
            if (mObjectIndexToArrayIndex.size() <= objectIndex)
            {
                mObjectIndexToArrayIndex.resize(static_cast<size_t>(objectIndex) + 1, InvalidArrayIndex);
            }
            const uint32_t previousArrayIndex = mObjectIndexToArrayIndex[objectIndex];
            if (previousArrayIndex != InvalidArrayIndex)
            {
                mObjects[previousArrayIndex] = value_type(std::forward<Args>(args)...);
                return mObjects[previousArrayIndex];
            }

            const uint32_t arrayIndex = static_cast<uint32_t>(mObjects.size());
            mObjectIndexToArrayIndex[objectIndex] = arrayIndex;

            mObjects.emplace_back(std::forward<Args>(args)...);

            ASSERT(arrayIndex <= mArrayIndexToObjectIndex.size(), "Array index should be less than or equal to the size of mArrayIndexToObjectIndex");
            if (arrayIndex == mArrayIndexToObjectIndex.size())
            {
                mArrayIndexToObjectIndex.emplace_back(index);
            }
            else
            {
                mArrayIndexToObjectIndex[arrayIndex] = index;
            }
            return mObjects.back();
        }

        constexpr void erase(const object_index_type index)
        {
            const auto objectIndex = to_object_index(index);
            const uint32_t arrayIndex = mObjectIndexToArrayIndex[objectIndex];
            const std::size_t lastIndex = mObjects.size() - 1;
            mObjects[arrayIndex] = std::move(mObjects[lastIndex]);
            mObjects.pop_back();
            const object_index_type lastIndexEntityID = mArrayIndexToObjectIndex[lastIndex];
            mObjectIndexToArrayIndex[to_object_index(lastIndexEntityID)] = arrayIndex;
            mObjectIndexToArrayIndex[objectIndex] = InvalidArrayIndex;
            mArrayIndexToObjectIndex[arrayIndex] = lastIndexEntityID;
            mArrayIndexToObjectIndex.pop_back();
        }

        [[nodiscard]] constexpr std::pair<iterator, bool> find(const object_index_type index)
        {
            const auto objectIndex = to_object_index(index);
            if (objectIndex >= mObjectIndexToArrayIndex.size())
            {
                return { iterator{ mObjects.size(), this }, false };
            }
            const uint32_t arrayIndex = mObjectIndexToArrayIndex[objectIndex];
            if (arrayIndex == InvalidArrayIndex)
            {
                return { iterator{ mObjects.size(), this }, false };
            }
            return { iterator{ arrayIndex, this }, true };
        }

        [[nodiscard]] constexpr std::pair<const_iterator, bool> find(const object_index_type index) const
        {
            const auto objectIndex = to_object_index(index);
            if (objectIndex >= mObjectIndexToArrayIndex.size())
            {
                return { const_iterator{ mObjects.size(), this }, false };
            }
            const uint32_t arrayIndex = mObjectIndexToArrayIndex[objectIndex];
            if (arrayIndex == InvalidArrayIndex)
            {
                return { const_iterator{ mObjects.size(), this }, false };
            }
            return { const_iterator{ arrayIndex, this }, true };
        }

        [[nodiscard]] constexpr std::optional<std::reference_wrapper<value_type>> lookup(const object_index_type index)
        {
            auto findResult = find(index);
            if (findResult.second)
            {
                ValueType& value = (*findResult.first).second;
                return std::optional<std::reference_wrapper<value_type>>{ std::ref(value) };
            }
            return std::nullopt;
        }

        [[nodiscard]] constexpr std::optional<std::reference_wrapper<const value_type>> lookup(const object_index_type index) const
        {
            auto findResult = find(index);
            if (findResult.second)
            {
                const ValueType& value = (*findResult.first).second;
                return std::optional<std::reference_wrapper<const value_type>>{ std::cref(value) };
            }
            return std::nullopt;
        }

        constexpr void reserve(const size_t size)
        {
            mObjects.reserve(size);
            mObjectIndexToArrayIndex.resize(size, InvalidArrayIndex);
        }

        [[nodiscard]] constexpr bool empty() const
        {
            return mObjects.empty();
        }

        [[nodiscard]] constexpr size_t size() const
        {
            return mObjects.size();
        }

        [[nodiscard]] constexpr bool contains(const object_index_type index) const
        {
            auto findResult = lookup(index);
            return findResult.has_value();
        }

        constexpr void clear()
        {
            mObjects.clear();
            mArrayIndexToObjectIndex.clear();
            mObjectIndexToArrayIndex.clear();
        }

        [[nodiscard]] const std::vector<object_index_type>& GetArrayIndexToObjectIndexList() const
        {
            return mArrayIndexToObjectIndex;
        }

        [[nodiscard]] const std::vector<array_index_type>& GetObjectIndexToArrayIndexList() const
        {
            return mObjectIndexToArrayIndex;
        }

        [[nodiscard]] constexpr value_type* data()
        {
            return mObjects.data();
        }

        [[nodiscard]] constexpr const value_type* data() const
        {
            return mObjects.data();
        }

        void swap(sparse_map& other) noexcept
        {
            mObjects.swap(other.mObjects);
            mArrayIndexToObjectIndex.swap(other.mArrayIndexToObjectIndex);
            mObjectIndexToArrayIndex.swap(other.mObjectIndexToArrayIndex);
        }

        [[nodiscard]] constexpr auto begin()
        {
            return iterator{ 0, this };
        }

        [[nodiscard]] constexpr auto end()
        {
            return sparse_map_sentinel{};
        }

        [[nodiscard]] constexpr auto begin() const
        {
            return const_iterator{ 0, this };
        }

        [[nodiscard]] constexpr auto end() const
        {
            return sparse_map_sentinel{};
        }

    private:

        [[nodiscard]] constexpr size_t to_object_index(object_index_type index) const
        {
            return mObjectIndexTransformFunc(index);
        }
    private:

        std::vector<value_type> mObjects;
        std::vector<object_index_type> mArrayIndexToObjectIndex;
        std::vector<array_index_type> mObjectIndexToArrayIndex;
        [[no_unique_address]] object_index_transform_func mObjectIndexTransformFunc;
    };

}