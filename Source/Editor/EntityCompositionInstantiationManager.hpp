#pragma once
#include <map>
#include <vector>

#include "Engine/Asset/AssetIDTypes.hpp"
#include "Engine/ECS/EntityID.hpp"
#include "Engine/ECS/ECSHandle.hpp"

namespace CLX
{
	struct EntityCompositionInstantiation final
	{
		EntityID rootEntityID;
		ECSHandle ecsHandle;
		EntityCompositionAssetID parentComposition;
	};

	class EntityCompositionInstantiationManager final
	{
	public:

		/*std::vector<EntityCompositionInstantiation>& GetInstantiations(EntityCompositionAssetHandle entityCompositionAssetHandle)
		{
            return map[entityCompositionAssetHandle];
		}*/

		std::optional<std::span<const EntityCompositionInstantiation>> GetInstantiations(EntityCompositionAssetID entityCompositionAssetHandle) const
		{
			auto it = map.find(entityCompositionAssetHandle);
			if (it != map.end())
			{
				return std::span<const EntityCompositionInstantiation>(it->second);
			}
			return std::nullopt;
		}

        const std::map<EntityCompositionAssetID, std::vector<EntityCompositionInstantiation>>& GetAllInstantiations() const
        {
            return map;
        }

		void Add(EntityCompositionAssetID entityCompositionAssetHandle, EntityCompositionInstantiation instantiation)
		{
            map[entityCompositionAssetHandle].push_back(std::move(instantiation));
		}

        void Clear()
        {
            map.clear();
        }

	private:

		std::map<EntityCompositionAssetID, std::vector<EntityCompositionInstantiation>> map;
	};
}