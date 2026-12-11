/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FObservationDigestBuilder — AI-MISS-1 / spec FR-011.
 *
 * Produces a compact JSON observation for a model context:
 *   - the N nearest entities to the observer (camera location),
 *   - the camera frame the observation was taken from,
 *   - the most recent structured events.
 *
 * The result is guaranteed to be valid JSON and is sized against a configurable
 * byte budget. When the requested summary does not fit, the builder degrades
 * deterministically: it first reduces the number of entities/events, then drops
 * the per-entity component list, and finally returns a metadata-only frame. It
 * never truncates the JSON document mid-object.
 *
 * The builder is headless: it reads an FWorldSnapshot plus a caller-supplied
 * event list and never touches a device or the Runtime module.
 */

#pragma once

#include "Core/String.h"
#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"
#include "World/WorldSnapshot.h"

namespace hlvm
{
	struct FObservationDigestOptions
	{
		/** Hard byte budget for the serialized JSON. */
		TUINT32 MaxBytes = 2048;
		/** Upper bound on entities to include. */
		TUINT32 NearestEntityCount = 8;
		/** Upper bound on recent events to include. */
		TUINT32 RecentEventCount = 8;
		/** Per-string byte cap for names, types, and messages. */
		TUINT32 MaxStringBytes = 64;
		/** Include component type names for included entities when the budget allows. */
		bool bIncludeComponents = true;
	};

	struct FObservationDigestResult
	{
		FString Json;

		/** Actual serialized size in bytes. */
		TUINT32 ByteCount = 0;
		/** True when ByteCount <= Options.MaxBytes. */
		bool bWithinBudget = false;

		TUINT32 IncludedEntityCount = 0;
		TUINT32 IncludedEventCount = 0;

		/** Wall-clock build time; the L2 test asserts the <16 ms budget. */
		double ElapsedMilliseconds = 0.0;
	};

	class FObservationDigestBuilder
	{
	public:
		static constexpr const char* SchemaId = "hlvm.observation-digest/1";

		/**
		 * Build a digest. CameraFrame supplies the observation origin and the
		 * camera-frame reference written into the JSON.
		 */
		HLVM_NODISCARD static FObservationDigestResult Build(const FWorldSnapshot& Snapshot,
			const FWorldCameraFrame& CameraFrame, const TVector<FWorldEventRecord>& RecentEvents,
			const FObservationDigestOptions& Options = FObservationDigestOptions());
	};
} // namespace hlvm
