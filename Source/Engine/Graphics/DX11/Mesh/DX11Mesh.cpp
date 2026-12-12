#include "Engine/Precompiled/EnginePch.hpp"
#include "Engine/Graphics/DX11/Mesh/DX11Mesh.hpp"
#include "Engine/Graphics/DX11/DX11Factory.hpp"

#undef min
#undef max

namespace CLX
{

	DX11Mesh::DX11Mesh(const MeshData<Vertex>& meshData, ID3D11Device& device, Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext)
		: mDeviceContext(deviceContext)
		, mMeshData(meshData)
		, mVertexBuffer(device, mMeshData.vertices.data(), static_cast<unsigned int>(sizeof(Vertex) * mMeshData.vertices.size()))
	{
        auto positionRange = mMeshData.vertices | std::views::transform([](const Vertex& vertex) { return vertex.position; });
		mBoundingBox = CreateAABB3FromPoints(positionRange);
		mIndexBuffer = DX11Factory::CreateIndexBuffer(device, mMeshData.indices.data(), sizeof(unsigned int) * static_cast<unsigned int>(mMeshData.indices.size()));
	}

	const AABB3f& DX11Mesh::GetBoundingBox() const
	{
		return mBoundingBox;
	}
}