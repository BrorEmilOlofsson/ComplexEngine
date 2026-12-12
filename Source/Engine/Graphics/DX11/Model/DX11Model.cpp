#include "Engine/Precompiled/EnginePch.hpp"
#include "DX11Model.hpp"

namespace CLX
{

	DX11Model::DX11Model(std::vector<DX11Mesh>&& meshData, ID3D11Device& device, Microsoft::WRL::ComPtr<ID3D11DeviceContext> context)
		: mContext(context)
		, mMeshes(std::move(meshData))
	{
		device;
		mBoundingBox = CreateBoundingBox(std::views::transform(mMeshes, [](const DX11Mesh& mesh) { return mesh.GetMeshData(); }));
	}

	const AABB3f& DX11Model::GetBoundingBox() const
	{
		return mBoundingBox;
	}
}