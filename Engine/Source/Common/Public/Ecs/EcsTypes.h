/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * EcsTypes - entity handles and small value types shared by the ECS.
 *
 * FEntity is a generational handle. Index names the storage slot and
 * Generation distinguishes a live occupant from a stale handle that still
 * points at that slot after a destroy/recycle. A default-constructed handle is
 * invalid, and a handle only refers to a live entity when both fields match
 * the world's current slot state.
 */

#pragma once

#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"

namespace hlvm
{
	// Small, dependency-free vector for the headless Common ECS. The Runtime
	// mirror converts this to glm-backed FVec3 at the FNode boundary.
	struct FEcsVec3
	{
		TFP32 X = 0.0F;
		TFP32 Y = 0.0F;
		TFP32 Z = 0.0F;

		constexpr FEcsVec3() noexcept = default;

		constexpr FEcsVec3(TFP32 InX, TFP32 InY, TFP32 InZ) noexcept
			: X(InX)
			, Y(InY)
			, Z(InZ)
		{
		}

		HLVM_NODISCARD constexpr bool operator==(const FEcsVec3& Other) const noexcept
		{
			return X == Other.X && Y == Other.Y && Z == Other.Z;
		}

		HLVM_NODISCARD constexpr bool operator!=(const FEcsVec3& Other) const noexcept
		{
			return !(*this == Other);
		}
	};

	// Generational entity handle. Copyable and trivially comparable so it can
	// be stored in telemetry or a prefab result without owning any state.
	struct FEntity
	{
		static constexpr TUINT32 kInvalidIndex = 0xFFFFFFFFu;

		TUINT32 Index = kInvalidIndex;
		TUINT32 Generation = 0;

		constexpr FEntity() noexcept = default;

		constexpr FEntity(TUINT32 InIndex, TUINT32 InGeneration) noexcept
			: Index(InIndex)
			, Generation(InGeneration)
		{
		}

		HLVM_NODISCARD constexpr bool IsValid() const noexcept
		{
			return Index != kInvalidIndex;
		}

		HLVM_NODISCARD constexpr bool operator==(const FEntity& Other) const noexcept
		{
			return Index == Other.Index && Generation == Other.Generation;
		}

		HLVM_NODISCARD constexpr bool operator!=(const FEntity& Other) const noexcept
		{
			return !(*this == Other);
		}
	};
} // namespace hlvm
