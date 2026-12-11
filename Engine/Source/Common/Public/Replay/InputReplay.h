/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FInputRecorder / FInputPlayback — input record/replay with per-frame
 * checksums (spec FR-005, task T-014).
 *
 * A recording is an ordered list of FReplayInputFrame plus the checksum chain
 * that the recording produced. The chain is folded with the slice's shared
 * determinism primitives (FTickHasher / FTickHashChain), so a replay only
 * matches when it reconstructs the exact same input bytes in the same order.
 *
 * Determinism contract:
 *   - Same frame stream + same root seed -> identical per-frame checksums and
 *     identical final checksum on every run and every process.
 *   - A single changed axis/button changes the checksum at that frame and every
 *     later frame (the chain keeps the divergence).
 *   - Playback never mutates the recording; it recomputes the chain.
 *
 * The header is a headless Common interface; the implementation lives in
 * Private/Replay/InputReplay.cpp and never touches a device.
 */

#pragma once

#include "Core/Container/ContainerDefinition.h"
#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"
#include "Determinism/TickHash.h"

namespace hlvm
{
	/**
	 * One frame of recorded input. Axes are normalized [-1, 1]; the two masks
	 * are bitfields so a frame is trivially canonical and checksummable without
	 * ambiguous string ordering.
	 */
	struct FReplayInputFrame
	{
		TUINT64 FrameIndex = 0;
		TFLOAT	MoveX = 0.0F;
		TFLOAT	MoveY = 0.0F;
		TFLOAT	LookX = 0.0F;
		TFLOAT	LookY = 0.0F;
		TUINT32 ButtonMask = 0;
		TUINT32 ActionMask = 0;
	};

	/** Sentinel for "no frame diverged" in a replay result. */
	inline constexpr TUINT64 kNoReplayDivergence = ~static_cast<TUINT64>(0);

	/**
	 * Hash of one frame's input state, independent of any chain. Exposed so a
	 * capsule or an external tool can verify a single frame without replaying.
	 */
	HLVM_NODISCARD TUINT64 ComputeInputStateHash(const FReplayInputFrame& Frame) noexcept;

	/**
	 * Records a frame stream and the checksum chain it produces.
	 */
	class FInputRecorder
	{
	public:
		FInputRecorder() noexcept = default;

		/** Clear frames and reseed the checksum chain. */
		void Reset(TUINT64 InRootSeed) noexcept;

		/** Append one frame and return its per-frame checksum. */
		TUINT64 RecordFrame(const FReplayInputFrame& Frame);

		HLVM_NODISCARD TUINT64 GetRootSeed() const noexcept;

		HLVM_NODISCARD TUINT64 GetFrameCount() const noexcept;

		HLVM_NODISCARD const TVector<FReplayInputFrame>& GetFrames() const noexcept;

		HLVM_NODISCARD const TVector<TUINT64>& GetFrameChecksums() const noexcept;

		/** Last checksum of the chain; 0 when nothing was recorded. */
		HLVM_NODISCARD TUINT64 GetFinalChecksum() const noexcept;

	private:
		TUINT64						RootSeed = 0;
		FTickHashChain				Chain;
		TVector<FReplayInputFrame>	Frames;
		TVector<TUINT64>			FrameChecksums;
	};

	/**
	 * Outcome of comparing a replayed checksum chain with a recorded one.
	 */
	struct FInputReplayResult
	{
		/** True only when every expected checksum equals the replayed one. */
		bool bMatched = true;

		/** First frame whose checksum differed, or kNoReplayDivergence. */
		TUINT64 FirstDivergentFrame = kNoReplayDivergence;

		/** Recorded checksum at the first divergence. */
		TUINT64 ExpectedChecksum = 0;

		/** Replayed checksum at the first divergence. */
		TUINT64 ActualChecksum = 0;

		/** Final checksum of the replayed chain. */
		TUINT64 ReplayedFinalChecksum = 0;
	};

	/**
	 * Replays a recorded frame stream without mutating it.
	 */
	class FInputPlayback
	{
	public:
		/**
		 * Recompute the chain over Frames and compare it to ExpectedChecksums.
		 * A length mismatch counts as a divergence.
		 */
		static FInputReplayResult Replay(const TVector<FReplayInputFrame>& Frames,
			const TVector<TUINT64>& ExpectedChecksums, TUINT64 RootSeed);

		/**
		 * Same comparison, and also returns every replayed checksum plus the
		 * final chain value so a capsule can persist them.
		 */
		static FInputReplayResult ReplayAndCollect(const TVector<FReplayInputFrame>& Frames,
			const TVector<TUINT64>& ExpectedChecksums, TUINT64 RootSeed,
			TVector<TUINT64>& OutChecksums, TUINT64& OutFinalChecksum);
	};
} // namespace hlvm
