#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Engine/Math/Dimension2.hpp"
#include "Engine/Math/Point2.hpp"

namespace CLX
{

	struct GBufferData final
	{
		void* srv = nullptr;
		std::string name;
	};

	class RenderContext final
	{
	public:

		template<typename T>
		explicit RenderContext(const T& data)
			: mConcept(std::make_unique<Model<T>>(data))
		{
		}

		template<typename T>
		explicit RenderContext(T&& data)
			: mConcept(std::make_unique<Model<T>>(std::move(data)))
		{
		}

		RenderContext(const RenderContext&) = delete;
		RenderContext(RenderContext&&) noexcept = default;
		RenderContext& operator=(const RenderContext&) = delete;
		RenderContext& operator=(RenderContext&&) = default;

		template<typename T>
		[[nodiscard]] T* Cast()
		{
			if (Model<T>* p = dynamic_cast<Model<T>*>(mConcept.get()))
			{
				return &p->GetUnderlying();
			}
			return nullptr;
		}

		template<typename T>
		[[nodiscard]] const T* Cast() const
		{
			if (const Model<T>* p = dynamic_cast<const Model<T>*>(mConcept.get()))
			{
				return &p->GetUnderlying();
			}
			return nullptr;
		}

		template<typename T>
		[[nodiscard]] T& CastUnsafe()
		{
            return static_cast<Model<T>*>(mConcept.get())->GetUnderlying();
		}

		template<typename T>
		[[nodiscard]] const T& CastUnsafe() const
		{
            return static_cast<const Model<T>*>(mConcept.get())->GetUnderlying();
		}

		[[nodiscard]] std::vector<void*> GetGBufferSRVs() const
		{
			return mConcept->GetGBufferSRVs();
		}

		[[nodiscard]] Dimension2u GetBufferSize() const
		{
			return mConcept->GetBufferSize();
		}

		[[nodiscard]] uint32_t GetObjectIDAt(const Point2i& point)
		{
			return mConcept->GetObjectIDAt(point);
		}

		[[nodiscard]] void* GetOutputRenderTarget()
		{
			return mConcept->GetOutputRenderTarget();
		}

		[[nodiscard]] void* GetOutputSRV()
		{
			return mConcept->GetOutputSRV();
		}

		void ResizeBuffers(const Dimension2u& size)
		{
			mConcept->ResizeBuffers(size);
		}

		void ClearBuffers()
		{
			mConcept->ClearBuffers();
		}

		void SetGBufferRenderTargets()
		{
			mConcept->SetGBufferRenderTargets();
		}
		
		void SetOutputRenderTarget()
		{
			mConcept->SetOutputRenderTarget();
		}

		void SetGBufferShaderResources()
		{
			mConcept->SetGBufferShaderResources();
		}

	private:

		class Concept
		{
		public:

			Concept() = default;
			virtual ~Concept() {}

			virtual std::vector<void*> GetGBufferSRVs() = 0;
			virtual Dimension2u GetBufferSize() = 0;
			virtual uint32_t GetObjectIDAt(const Point2i& point) = 0;
			virtual void* GetOutputRenderTarget() = 0;
			virtual void* GetOutputSRV() = 0;
			virtual void ResizeBuffers(const Dimension2u& size) = 0;
			virtual void ClearBuffers() = 0;
			virtual void SetOutputRenderTarget() = 0;
			virtual void SetGBufferRenderTargets() = 0;
			virtual void SetGBufferShaderResources() = 0;
		};

		template<typename T>
		class Model final : public Concept
		{
		public:

			template<typename U>
			explicit Model(const U& object)
				: mObject(object)
			{
			}

			template<typename U>
			explicit Model(U&& object)
				: mObject(std::move(object))
			{
			}

			[[nodiscard]] T& GetUnderlying()
			{
				return mObject;
			}

			[[nodiscard]] const T& GetUnderlying() const
			{
				return mObject;
			}

			std::vector<void*> GetGBufferSRVs() override
			{
				return mObject.GetGBufferSRVs();
			}

			Dimension2u GetBufferSize() override
			{
				return mObject.GetBufferSize();
			}

			uint32_t GetObjectIDAt(const Point2i& point) override
			{
				return mObject.GetObjectIDAt(point);
			}

			void* GetOutputRenderTarget() override
			{
				return &mObject.GetOutputRenderTarget();
			}

			void* GetOutputSRV() override
			{
				return mObject.GetOutputSRV();
			}

			void ResizeBuffers(const Dimension2u& size) override
			{
				mObject.ResizeBuffers(size);
			}

			void ClearBuffers() override
			{
				mObject.ClearBuffers();
			}

			void SetOutputRenderTarget()
			{
				mObject.SetOutputRenderTarget();
			}

			void SetGBufferRenderTargets()
			{
				mObject.SetGBufferRenderTargets();
			}

			void SetGBufferShaderResources() override
			{
				mObject.SetGBufferShaderResources();
			}
		private:

			T mObject = {};
		};

	private:

		std::unique_ptr<Concept> mConcept;
	};
}
