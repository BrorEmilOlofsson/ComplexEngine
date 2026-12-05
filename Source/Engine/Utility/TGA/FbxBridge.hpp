#pragma once

#include <cstddef>
#include <cstdint>

namespace TGA::FBX
{
	struct Vertex;
}

namespace CLX
{
	struct FbxMeshView
	{
		const TGA::FBX::Vertex* vertices;
		std::size_t vertexCount;
		const std::uint32_t* indices;
		std::size_t indexCount;
	};
}

// Keep ownership of the SDK's C++ objects in the MSVC DLL.
#ifdef _MSC_VER
#define CLX_FBX_API __declspec(dllexport)
#else
#define CLX_FBX_API __declspec(dllimport)
#endif

extern "C"
{
	CLX_FBX_API void* LoadFbxMesh(const char* path, CLX::FbxMeshView* mesh, int* result) noexcept;
	CLX_FBX_API void FreeFbxMesh(void* mesh) noexcept;
}

#undef CLX_FBX_API
