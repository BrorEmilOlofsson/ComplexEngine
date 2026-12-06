#pragma once
#include <vector>
#include <typeindex>
#include <cassert>
#include <limits>

#include "Engine/CLXSTL/fundamental_function_definitions.hpp"

namespace CLX
{
	struct DynamicMemoryArenaHandle final
	{
		size_t id = std::numeric_limits<size_t>::max();

		[[nodiscard]] explicit operator size_t() const
		{
			return id;
		}
	};

	constexpr std::size_t AlignUp(std::size_t n, std::size_t a)
	{
		return (n + (a - 1)) & ~(a - 1);
	}


	//template<typename T>
	//class DynamicMemoryArenaIterator
	//{
	//public:

	//	constexpr Iterator(DynamicMemoryArena* arena, size_t index = 0)
	//		: mArena(arena)
	//		, mIndex(index)
	//	{}

	//	Iterator& operator++()
	//	{
	//		++mIndex;
	//		return *this;
	//	}
	//	[[nodiscard]] DynamicMemoryArenaHandle operator*() const
	//	{
	//		return mArena->mObjects[mIndex].handle;
	//	}
	//	[[nodiscard]] constexpr bool operator==(const Iterator& other) const
	//	{
	//		return mIndex == other.mIndex && mArena == other.mArena;
	//	}

	//private:

	//	DynamicMemoryArena* mArena = nullptr;
	//	size_t mIndex = 0;

	//};



	//class DynamicMemoryArenaSentinel
	//{
	//};

 //   constexpr bool operator==(const Iterator<DynamicMemoryArenaHandle>& lhs, const DynamicMemoryArenaSentinel& rhs)
 //   {
 //       return lhs == rhs;
 //   }

	class DynamicMemoryArena final
	{
	private:


		struct MemoryObject
		{
			DynamicMemoryArenaHandle handle;
			clxstd::DestroyFunction destroy = nullptr;
			clxstd::CopyAssignFunction copyAssign = nullptr;
#ifdef _DEBUG
			std::type_index type;
#endif
		};
	public:

		//using iterator = Iterator;
		//using sentinel = DynamicMemoryArenaSentinel;

		DynamicMemoryArena(size_t defaultCapacity = 0);
		~DynamicMemoryArena();

		DynamicMemoryArena(const DynamicMemoryArena&);
		DynamicMemoryArena(DynamicMemoryArena&&) noexcept;
		DynamicMemoryArena& operator=(const DynamicMemoryArena&);
		DynamicMemoryArena& operator=(DynamicMemoryArena&&) noexcept;

		template<typename T, typename... Args>
		[[nodiscard]] DynamicMemoryArenaHandle Allocate(Args&&... args);

		[[nodiscard]] DynamicMemoryArenaHandle AllocateUnsafe(size_t size, clxstd::InplaceConstructFunction inplaceAllocateFunction, clxstd::DestroyFunction destructFunction, clxstd::CopyAssignFunction copyAssignFunction, std::type_index type);

		template<typename T>
		[[nodiscard]] T& At(DynamicMemoryArenaHandle handle);

		template<typename T>
		[[nodiscard]] const T& At(DynamicMemoryArenaHandle handle) const;

		[[nodiscard]] size_t GetCapacity() const;
		[[nodiscard]] size_t GetSize() const;
		[[nodiscard]] size_t GetSizeLeft() const;

		[[nodiscard]] std::byte* MemoryAt(DynamicMemoryArenaHandle handle);
		[[nodiscard]] const std::byte* MemoryAt(DynamicMemoryArenaHandle handle) const;

		void Clear();

		//iterator begin()
		//{
  //          return iterator(this, 0);
		//}

  //      constexpr sentinel end() const
  //      {
  //          return sentinel();
  //      }

	private:

		void AllocateSize(size_t size);
		void Reallocate();

	private:
		std::byte* mStartPtr = nullptr;
		size_t mCapacity = 0;
		size_t mSize = 0;

		std::vector<MemoryObject> mObjects;
	};

	template<typename T, typename... Args>
	inline DynamicMemoryArenaHandle DynamicMemoryArena::Allocate(Args&&... args)
	{
		const size_t allocSize = sizeof(T);
		AllocateSize(allocSize);

		const size_t currentSize = GetSize();
		const DynamicMemoryArenaHandle memoryHandle{ currentSize };
		std::byte* currentMemory = mStartPtr + currentSize;
		new(currentMemory)T(std::forward<Args>(args)...);
		mSize += allocSize;
		MemoryObject memoryObject
		{
			.handle = memoryHandle,
			.destroy = CreateDestroyFunction<T>(),
			.copyAssign = CreateCopyAssignFunction<T>(),
#ifdef _DEBUG
			.typeInfo = &typeid(T)
#endif
		};
		mObjects.push_back(memoryObject);
		return memoryHandle;
	}

	template<typename T>
	inline T& DynamicMemoryArena::At(DynamicMemoryArenaHandle handle)
	{
		std::byte* byte = MemoryAt(handle);
		return *reinterpret_cast<T*>(byte);
	}

	template<typename T>
	inline const T& DynamicMemoryArena::At(DynamicMemoryArenaHandle handle) const
	{
		const std::byte* byte = MemoryAt(handle);
		return *reinterpret_cast<const T*>(byte);
	}

	inline std::byte* DynamicMemoryArena::MemoryAt(DynamicMemoryArenaHandle handle)
	{
		assert(GetCapacity() > handle.id);
		return mStartPtr + handle.id;
	}

	inline const std::byte* DynamicMemoryArena::MemoryAt(DynamicMemoryArenaHandle handle) const
	{
		assert(GetCapacity() > handle.id);
		return mStartPtr + handle.id;
	}

}
