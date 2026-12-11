/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * Text prefab format and deterministic instantiator.
 *
 * Format (line-oriented; '#' starts a comment):
 *
 *   entity Player {
 *       transform position=(1, 2, 3) rotation=(0, 0, 0) scale=(1, 1, 1)
 *       velocity linear=(0.5, 0, 0)
 *       health current=100 max=100
 *   }
 *
 * Parsing is two-phase: the text is fully parsed into FPrefabDocument first,
 * then entities are created in file order. A malformed document therefore
 * never mutates the world, and two instantiations of the same text produce
 * the same entity handles in the same order.
 */

#pragma once

#include <string>
#include <vector>

#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"
#include "Ecs/EcsComponents.h"
#include "Ecs/EcsTypes.h"
#include "Ecs/EcsWorld.h"

namespace hlvm
{
	struct FPrefabComponent
	{
		enum class EKind : TUINT8
		{
			Transform,
			Velocity,
			Health,
		};

		EKind Kind = EKind::Transform;
		FTransformComponent Transform;
		FVelocityComponent Velocity;
		FHealthComponent Health;
	};

	struct FPrefabEntity
	{
		std::string Name;
		std::vector<FPrefabComponent> Components;
	};

	struct FPrefabDocument
	{
		std::vector<FPrefabEntity> Entities;
		bool bSuccess = false;
		std::string Error;
	};

	// One instantiated entity in file order.
	struct FPrefabEntityRecord
	{
		FEntity Entity;
		std::string Name;
	};

	struct FPrefabInstantiateResult
	{
		std::vector<FPrefabEntityRecord> Entities;
		bool bSuccess = false;
		std::string Error;

		HLVM_NODISCARD TSIZE GetEntityCount() const noexcept
		{
			return static_cast<TSIZE>(Entities.size());
		}
	};

	// Parse only; does not touch a world.
	HLVM_NODISCARD FPrefabDocument ParsePrefabText(const std::string& Text);

	// Apply an already-parsed document. Entities/materialize in file order.
	HLVM_NODISCARD FPrefabInstantiateResult InstantiatePrefab(FEcsWorld& World, const FPrefabDocument& Document);

	// Convenience: parse then instantiate.
	HLVM_NODISCARD FPrefabInstantiateResult InstantiatePrefabText(FEcsWorld& World, const std::string& Text);
} // namespace hlvm
