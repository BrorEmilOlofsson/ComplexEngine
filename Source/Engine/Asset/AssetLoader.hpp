#pragma once
#include <functional>
#include <filesystem>
#include <variant>
#include <vector>
#include <optional>
#include "Engine/Graphics/Texture/Texture.hpp"
#include "Engine/Graphics/Mesh/Mesh.hpp"
#include "Engine/Graphics/Model/Model.hpp"
#include "Engine/Graphics/Model/AnimatedModel.hpp"
#include "Engine/Graphics/Animation/Animation.hpp"
#include "Engine/Graphics/Shader/PixelShader.hpp"
#include "Engine/Graphics/Shader/VertexShader.hpp"
#include "Engine/Scene/Scene.hpp"
#include "Engine/Audio/Audio.hpp"
#include "Engine/ECS/EntityComposition.hpp"

namespace CLX
{

	struct FBXParseResult
	{
		std::variant<std::monostate, Model, AnimatedModel> model;
		std::vector<Animation> animations;
	};

	class AssetLoader final
	{
	public:

		AssetLoader() = default;

		[[nodiscard]] std::optional<Texture> LoadTexture(const std::filesystem::path& path) const
		{
			return mTextureLoader(path);
		}

		[[nodiscard]] std::optional<Mesh> LoadMesh(const std::filesystem::path& path) const
		{
			return mMeshLoader(path);
		}

		[[nodiscard]] FBXParseResult LoadFBX(const std::filesystem::path& path) const
		{
			return mFBXLoader(path);
		}

		[[nodiscard]] std::optional<PixelShader> LoadPixelShader(const std::filesystem::path& path) const
		{
			return mPixelShaderLoader(path);
		}

		[[nodiscard]] std::optional<VertexShader> LoadVertexShader(const std::filesystem::path& path) const
		{
			return mVertexShaderLoader(path);
		}

		[[nodiscard]] std::optional<EntityComposition> LoadEntityComposition(const std::filesystem::path& path) const
		{
			return mEntityCompositionLoader(path);
		}

		[[nodiscard]] std::optional<Scene> LoadScene(const std::filesystem::path& path) const
		{
			return mSceneLoader(path);
		}

        [[nodiscard]] std::optional<Audio> LoadAudio(const std::filesystem::path& path) const
        {
            return mAudioLoader(path);
        }

		void SetTextureLoader(std::function<std::optional<Texture>(const std::filesystem::path&)> loader)
		{
			mTextureLoader = std::move(loader);
		}

		void SetMeshLoader(std::function<std::optional<Mesh>(const std::filesystem::path&)> loader)
		{
			mMeshLoader = std::move(loader);
		}

		void SetFBXLoader(std::function<FBXParseResult(const std::filesystem::path&)> loader)
		{
			mFBXLoader = std::move(loader);
		}

		void SetPixelShaderLoader(std::function<std::optional<PixelShader>(const std::filesystem::path&)> loader)
		{
			mPixelShaderLoader = std::move(loader);
		}

		void SetVertexShaderLoader(std::function<std::optional<VertexShader>(const std::filesystem::path&)> loader)
		{
			mVertexShaderLoader = std::move(loader);
		}

		void SetEntityCompositionLoader(std::function<std::optional<EntityComposition>(const std::filesystem::path&)> loader)
		{
			mEntityCompositionLoader = std::move(loader);
		}

		void SetSceneLoader(std::function<std::optional<Scene>(const std::filesystem::path&)> loader)
		{
			mSceneLoader = std::move(loader);
        }

		void SetAudioLoader(std::function<std::optional<Audio>(const std::filesystem::path&)> loader)
		{
			mAudioLoader = std::move(loader);
		}

	private:

		std::function<std::optional<Texture>(const std::filesystem::path&)> mTextureLoader;
		std::function<std::optional<Mesh>(const std::filesystem::path&)> mMeshLoader;
		std::function<FBXParseResult(const std::filesystem::path&)> mFBXLoader;
		std::function<std::optional<PixelShader>(const std::filesystem::path&)> mPixelShaderLoader;
		std::function<std::optional<VertexShader>(const std::filesystem::path&)> mVertexShaderLoader;
		std::function<std::optional<EntityComposition>(const std::filesystem::path&)> mEntityCompositionLoader;
        std::function<std::optional<Scene>(const std::filesystem::path&)> mSceneLoader;
        std::function<std::optional<Audio>(const std::filesystem::path&)> mAudioLoader;
	};
}