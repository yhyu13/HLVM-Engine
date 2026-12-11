/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FReproCapsule — the minimum file set that reproduces a run (spec FR-006,
 * task T-015).
 *
 * A capsule bundles:
 *   - the scene snapshot (FWorldSnapshot from S3: entities, transforms, typed
 *     components, RNG stream positions, pending loads, camera, tick hash);
 *   - the recorded input frames and their per-frame checksum chain (T-014);
 *   - the root seed and build id;
 *   - the verdict the run produced and an optional failure class.
 *
 * Loading a capsule and replaying it recomputes the checksum chain and the
 * scene tick hash. A capsule "replays to the same verdict" only when both
 * match; a tampered input or scene changes the computed verdict.
 *
 * Storage is JSON (`hlvm.repro-capsule/1`). The scene is embedded as an object
 * rather than an escaped string so a human or agent can read it directly.
 *
 * The header is a headless Common interface; the implementation lives in
 * Private/Replay/ReproCapsule.cpp and never touches a device.
 */

#pragma once

#include "Core/Container/ContainerDefinition.h"
#include "Core/String.h"
#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"
#include "Replay/InputReplay.h"
#include "World/WorldSnapshot.h"

namespace hlvm
{
	struct FReproCapsule
	{
		static constexpr const char* SchemaId = "hlvm.repro-capsule/1";

		/** Build id of the process that produced the capsule. */
		FString BuildId;

		/** Recording test or scenario name. */
		FString TestName;

		/** Verdict the run produced: `passed` or `failed`. */
		FString ExpectedVerdict = FString(TXT("passed"));

		/** `none`, `assertion`, or an execution failure class. */
		FString FailureClass = FString(TXT("none"));

		/** Root seed shared by the input chain and the scene. */
		TUINT64 RootSeed = 0;

		/** Reproducible world state at the recorded tick. */
		FWorldSnapshot Scene;

		/** Recorded input frames, in order. */
		TVector<FReplayInputFrame> Inputs;

		/** Per-frame checksums the recording produced. */
		TVector<TUINT64> FrameChecksums;

		/** Final checksum of the recording chain. */
		TUINT64 FinalChecksum = 0;
	};

	/**
	 * Outcome of replaying a capsule.
	 */
	struct FReproCapsuleReplayResult
	{
		bool bChecksumsMatch = false;
		bool bSceneHashMatch = false;
		bool bInputsPresent = false;
		bool bVerdictMatch = false;

		/** First divergent input frame, or kNoReplayDivergence. */
		TUINT64 FirstDivergentFrame = kNoReplayDivergence;

		TUINT64 ComputedFinalChecksum = 0;
		TUINT64 ComputedSceneTickHash = 0;

		/** `passed` when replay reproduced inputs + scene, else `failed`. */
		FString ComputedVerdict;

		FString ExpectedVerdict;
	};

	/**
	 * Save / load / replay a repro capsule. All operations are device-free.
	 */
	class FReproCapsuleIO
	{
	public:
		/**
		 * Replay the capsule and fill the result. Returns false only when the
		 * capsule is structurally invalid; a content mismatch is reported in
		 * the result fields with ComputedVerdict == "failed".
		 */
		static bool Replay(const FReproCapsule& Capsule, FReproCapsuleReplayResult& OutResult);

		static bool SerializeToString(const FReproCapsule& Capsule, FString& OutJson);

		static bool DeserializeFromString(const FString& Json, FReproCapsule& OutCapsule);

		static bool Save(const FReproCapsule& Capsule, const FString& FilePath);

		static bool Load(FReproCapsule& OutCapsule, const FString& FilePath);
	};
} // namespace hlvm
