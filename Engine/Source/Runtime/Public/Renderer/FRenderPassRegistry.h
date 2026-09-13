/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * Render Pass Registry
 *
 * P0-06: a name -> factory registry for IRenderPass implementations.
 * Today FDeferredFrameRenderer hand-wires its passes via std::make_unique;
 * this registry is the seam that lets passes be enumerated and created by
 * name (tools, tests, data-driven pipelines). Scope is the registry itself;
 * integrating it into FDeferredFrameRenderer is a separate follow-up.
 */

#pragma once

#include "Core/String.h"
#include "Renderer/IRenderPass.h"

#include <functional>
#include <memory>
#include <unordered_map>

class FRenderPassRegistry
{
public:
	using FPassFactory = std::function<std::shared_ptr<IRenderPass>()>;

	static FRenderPassRegistry& Get()
	{
		static FRenderPassRegistry Instance;
		return Instance;
	}

	/**
	 * @brief Register a factory under a name.
	 * @return false when the name is already taken (no overwrite).
	 */
	bool Register(const FString& Name, FPassFactory Factory)
	{
		if (Factories.find(Name) != Factories.end())
		{
			return false;
		}
		Factories.emplace(Name, std::move(Factory));
		return true;
	}

	/**
	 * @brief Create a fresh pass instance by name.
	 * @return nullptr when the name is not registered.
	 */
	std::shared_ptr<IRenderPass> Create(const FString& Name) const
	{
		const auto It = Factories.find(Name);
		if (It == Factories.end())
		{
			return nullptr;
		}
		return It->second();
	}

	[[nodiscard]] bool IsRegistered(const FString& Name) const
	{
		return Factories.find(Name) != Factories.end();
	}

	[[nodiscard]] TUINT32 GetRegisteredCount() const
	{
		return static_cast<TUINT32>(Factories.size());
	}

private:
	FRenderPassRegistry() = default;
	std::unordered_map<FString, FPassFactory> Factories;
};
