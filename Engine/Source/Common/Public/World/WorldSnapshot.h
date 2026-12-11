/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FWorldSnapshot — portable, deterministic capture of a playable world
 * (spec FR-010).
 *
 * A snapshot stores the pieces that make a tick reproducible:
 *   - entities, their transforms, and their typed components;
 *   - named RNG stream seeds and current positions (FRngStreamGraph state);
 *   - pending async loads, so a scene that is still streaming is captured as
 *     "these loads are in flight" instead of silently losing them;
 *   - the camera frame used for observation;
 *   - the derived per-tick hash, so a reload can prove it restored the exact
 *     state without replaying.
 *
 * Storage is JSON (`hlvm.world-snapshot/1`) via RapidJSON. Arrays keep their
 * authored order; callers that want a canonical form sort entities by id,
 * streams by name, and pending loads by path before saving.
 *
 * The header is an interface (Public/); the implementation lives in
 * Private/World/WorldSnapshot.cpp. It depends only on Common/Determinism for
 * hashing, so it is headless-testable and never touches a device.
 */

#pragma once

#include "Core/Container/ContainerDefinition.h"
#include "Core/String.h"
#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"

namespace hlvm
{
	/**
	 * Plain 3-component vector. Kept independent of the renderer's math types so
	 * a snapshot can be read and written without a GPU or Runtime module.
	 */
	struct FWorldVec3
	{
		TFLOAT X = 0.0F;
		TFLOAT Y = 0.0F;
		TFLOAT Z = 0.0F;
	};

	inline bool operator==(const FWorldVec3& Lhs, const FWorldVec3& Rhs)
	{
		return Lhs.X == Rhs.X && Lhs.Y == Rhs.Y && Lhs.Z == Rhs.Z;
	}

	inline bool operator!=(const FWorldVec3& Lhs, const FWorldVec3& Rhs)
	{
		return !(Lhs == Rhs);
	}

	/**
	 * Translation / Euler rotation in degrees / scale. Euler is used instead of a
	 * quaternion so the saved JSON is directly diffable by a human or an agent.
	 */
	struct FWorldTransform
	{
		FWorldVec3 Location;
		FWorldVec3 Rotation;
		FWorldVec3 Scale{ 1.0F, 1.0F, 1.0F };
	};

	inline bool operator==(const FWorldTransform& Lhs, const FWorldTransform& Rhs)
	{
		return Lhs.Location == Rhs.Location && Lhs.Rotation == Rhs.Rotation
			&& Lhs.Scale == Rhs.Scale;
	}

	inline bool operator!=(const FWorldTransform& Lhs, const FWorldTransform& Rhs)
	{
		return !(Lhs == Rhs);
	}

	enum class EWorldComponentValueType : TUINT8
	{
		Bool,
		Int,
		Float,
		Vec3,
		String,
	};

	/**
	 * One typed component value. The type tag is stored explicitly so a diff can
	 * report the same representation the snapshot holds.
	 */
	struct FWorldComponentValue
	{
		EWorldComponentValueType Type = EWorldComponentValueType::Float;
		bool					 BoolValue = false;
		TINT64					 IntValue = 0;
		TFLOAT					 FloatValue = 0.0F;
		FWorldVec3				 Vec3Value;
		FString					 StringValue;

		static FWorldComponentValue MakeBool(bool Value)
		{
			FWorldComponentValue Result;
			Result.Type = EWorldComponentValueType::Bool;
			Result.BoolValue = Value;
			return Result;
		}

		static FWorldComponentValue MakeInt(TINT64 Value)
		{
			FWorldComponentValue Result;
			Result.Type = EWorldComponentValueType::Int;
			Result.IntValue = Value;
			return Result;
		}

		static FWorldComponentValue MakeFloat(TFLOAT Value)
		{
			FWorldComponentValue Result;
			Result.Type = EWorldComponentValueType::Float;
			Result.FloatValue = Value;
			return Result;
		}

		static FWorldComponentValue MakeVec3(const FWorldVec3& Value)
		{
			FWorldComponentValue Result;
			Result.Type = EWorldComponentValueType::Vec3;
			Result.Vec3Value = Value;
			return Result;
		}

		static FWorldComponentValue MakeString(const FString& Value)
		{
			FWorldComponentValue Result;
			Result.Type = EWorldComponentValueType::String;
			Result.StringValue = Value;
			return Result;
		}
	};

	inline bool operator==(const FWorldComponentValue& Lhs, const FWorldComponentValue& Rhs)
	{
		if (Lhs.Type != Rhs.Type)
		{
			return false;
		}

		switch (Lhs.Type)
		{
		case EWorldComponentValueType::Bool:
			return Lhs.BoolValue == Rhs.BoolValue;
		case EWorldComponentValueType::Int:
			return Lhs.IntValue == Rhs.IntValue;
		case EWorldComponentValueType::Float:
			return Lhs.FloatValue == Rhs.FloatValue;
		case EWorldComponentValueType::Vec3:
			return Lhs.Vec3Value == Rhs.Vec3Value;
		case EWorldComponentValueType::String:
			return Lhs.StringValue == Rhs.StringValue;
		}
		return false;
	}

	inline bool operator!=(const FWorldComponentValue& Lhs, const FWorldComponentValue& Rhs)
	{
		return !(Lhs == Rhs);
	}

	struct FWorldComponentField
	{
		FString				 Name;
		FWorldComponentValue Value;
	};

	struct FWorldComponent
	{
		FString							 Type;
		TVector<FWorldComponentField> Fields;
	};

	struct FWorldEntity
	{
		TUINT32							 Id = 0;
		FString							 Name;
		FWorldTransform					 Transform;
		TVector<FWorldComponent>		 Components;
	};

	/**
	 * A named deterministic RNG stream captured mid-run. Restoring Seed and
	 * State resumes the exact draw sequence.
	 */
	struct FWorldRngStreamState
	{
		FString Name;
		TUINT64 Seed = 0;
		TUINT64 State = 0;
	};

	/**
	 * An asynchronous load that had not completed when the snapshot was taken.
	 * Status is free-form ("pending", "in_flight", "failed") so the observer can
	 * explain why the scene is incomplete.
	 */
	struct FWorldPendingLoad
	{
		FString AssetPath;
		FString Status;
	};

	struct FWorldCameraFrame
	{
		FWorldVec3 Location;
		FWorldVec3 Target;
		TFLOAT	   FieldOfViewDegrees = 60.0F;
	};

	/**
	 * One structured event for the observation digest. Sequence disambiguates
	 * multiple events at the same tick.
	 */
	struct FWorldEventRecord
	{
		TUINT64 Tick = 0;
		TUINT64 Sequence = 0;
		FString Type;
		FString Message;
	};

	/**
	 * The complete world capture. TickHash is derived: call
	 * FWorldSnapshotIO::RefreshDerivedHash after mutating state, or let Save()
	 * compute it while writing.
	 */
	struct FWorldSnapshot
	{
		static constexpr const char* SchemaId = "hlvm.world-snapshot/1";

		TUINT64						 TickIndex = 0;
		TUINT64						 RootSeed = 0;
		FWorldCameraFrame			 Camera;
		TVector<FWorldEntity>		 Entities;
		TVector<FWorldRngStreamState> RngStreams;
		TVector<FWorldPendingLoad>	 PendingLoads;

		/** Derived from the state below; ignored by diffing. */
		TUINT64 TickHash = 0;
	};

	/**
	 * Save / load / hash a snapshot. All operations are device-free and
	 * allocation-only; failure is reported through the bool return.
	 */
	class FWorldSnapshotIO
	{
	public:
		/** Hash only the reproducible state (not the derived TickHash or schema). */
		HLVM_NODISCARD static TUINT64 ComputeStateHash(const FWorldSnapshot& Snapshot);

		/** Fold (root seed, tick index, state hash) into one per-tick hash. */
		HLVM_NODISCARD static TUINT64 ComputeTickHash(const FWorldSnapshot& Snapshot);

		/** Recompute and store Snapshot.TickHash. */
		static void RefreshDerivedHash(FWorldSnapshot& Snapshot);

		/** Serialize to a deterministic, pretty-printed JSON string. */
		HLVM_NODISCARD static bool SerializeToString(const FWorldSnapshot& Snapshot, FString& OutJson);

		/** Parse a JSON string produced by SerializeToString. */
		HLVM_NODISCARD static bool DeserializeFromString(const FString& Json, FWorldSnapshot& OutSnapshot);

		/** Write JSON to FilePath (creates no directories). */
		HLVM_NODISCARD static bool Save(const FWorldSnapshot& Snapshot, const FString& FilePath);

		/** Read JSON from FilePath and verify the stored derived hash when present. */
		HLVM_NODISCARD static bool Load(FWorldSnapshot& OutSnapshot, const FString& FilePath);

		HLVM_NODISCARD static const FWorldEntity* FindEntity(const FWorldSnapshot& Snapshot, TUINT32 Id);

		HLVM_NODISCARD static FWorldEntity* FindEntity(FWorldSnapshot& Snapshot, TUINT32 Id);
	};
} // namespace hlvm
