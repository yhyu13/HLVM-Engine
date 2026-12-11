/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * Built-in gameplay components for the minimal ECS, plus the registration
 * helper that binds their stable prefab names.
 *
 * These types intentionally use the dependency-free FEcsVec3 rather than glm.
 * The Runtime mirror converts them to FVec3 at the FNode boundary, keeping the
 * ECS core headless and independent of the render layer.
 */

#pragma once

#include <string>

#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"
#include "Ecs/EcsTypes.h"
#include "Ecs/EcsWorld.h"

namespace hlvm
{
	// Human-readable entity name; used by the FNode mirror for node names.
	struct FNameComponent
	{
		std::string Value;
	};

	struct FTransformComponent
	{
		FEcsVec3 Position;
		FEcsVec3 Rotation;
		FEcsVec3 Scale{ 1.0F, 1.0F, 1.0F };
	};

	struct FVelocityComponent
	{
		FEcsVec3 Linear;
	};

	struct FHealthComponent
	{
		TINT32 Current = 0;
		TINT32 Max = 0;
	};

	// Register the stable prefab names for the built-in components. Safe to
	// call more than once; later calls overwrite the same name -> id mapping.
	inline void RegisterBuiltinEcsComponents(FEcsWorld& World)
	{
		World.RegisterComponent<FNameComponent>("name");
		World.RegisterComponent<FTransformComponent>("transform");
		World.RegisterComponent<FVelocityComponent>("velocity");
		World.RegisterComponent<FHealthComponent>("health");
	}
} // namespace hlvm
