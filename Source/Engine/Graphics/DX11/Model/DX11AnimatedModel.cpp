#include "Engine/Precompiled/EnginePch.hpp"
#include "DX11AnimatedModel.hpp"

#ifdef _WIN32

namespace CLX
{
	
	DX11AnimatedModel::DX11AnimatedModel(std::vector<DX11Mesh>&& meshData, const Skeleton& skeleton,
		ID3D11Device& device, Microsoft::WRL::ComPtr<ID3D11DeviceContext> context)
		: mContext(context)
		, mSkeleton(skeleton)
		, mMeshes(std::move(meshData))
	{
		device;
		mBoundingBox = CreateBoundingBox(std::views::transform(mMeshes, [](const DX11Mesh& mesh) { return mesh.GetMeshData(); }));
	}

	const AABB3f& DX11AnimatedModel::GetBoundingBox() const
	{
		return mBoundingBox;
	}

	const Skeleton& DX11AnimatedModel::GetSkeleton() const
	{
		return mSkeleton;
	}
}

#endif