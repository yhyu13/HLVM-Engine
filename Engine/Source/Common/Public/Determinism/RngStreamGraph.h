/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FRngStreamGraph — named deterministic RNG streams derived from one root seed.
 *
 * Every consumer (gameplay, spawning, AI, effects, ...) opens a named stream.
 * The stream seed is a pure function of (root seed, name), so two runs with
 * the same root seed observe the same stream state at the same tick, without
 * sharing one global generator and without ordering coupling between
 * subsystems.
 *
 * Each stream is a splitmix64 generator. splitmix64 was chosen because it is
 * a tiny, allocation-free, platform-stable 64-bit transition with full
 * avalanche; it has no floating point and no endianness dependence.
 *
 * Determinism contract:
 *   - Reset(RootSeed) followed by CreateStream() calls in any order produces
 *     the same seed for a given name (creation order does not matter).
 *   - A stream's sequence depends only on its own seed and number of draws,
 *     not on draws from other streams.
 *   - GetStreamState()/SetStreamState() allow a snapshot to resume a stream
 *     exactly where it stopped.
 */

#pragma once

#include <cmath>

#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"
#include "Utility/Deterministic/DeterministicRng.h"

#include <string>
#include <vector>

namespace hlvm
{
	class FRngStreamGraph
	{
	public:
		static constexpr TUINT32 kInvalidStream = 0xFFFFFFFFu;

		FRngStreamGraph() = default;

		explicit FRngStreamGraph(TUINT64 InRootSeed) noexcept;

		// Clear all streams and set the root seed for future CreateStream calls.
		void Reset(TUINT64 InRootSeed) noexcept;

		HLVM_NODISCARD TUINT64 GetRootSeed() const noexcept;

		// Register (or find) a named stream. Calling twice with the same name
		// returns the same id and does not reset its state. Returns
		// kInvalidStream for a null/empty name.
		TUINT32 CreateStream(const char* InName);

		HLVM_NODISCARD TUINT32 FindStream(const char* InName) const noexcept;

		HLVM_NODISCARD TUINT32 GetStreamCount() const noexcept;

		// Name pointer is owned by the graph and stays valid until the next
		// CreateStream() call that grows the stream list.
		HLVM_NODISCARD const char* GetStreamName(TUINT32 StreamId) const noexcept;

		HLVM_NODISCARD TUINT64 GetStreamSeed(TUINT32 StreamId) const noexcept;

		HLVM_NODISCARD TUINT64 GetStreamState(TUINT32 StreamId) const noexcept;

		// Restore a snapshot's stream position. Ignored for an invalid id.
		void SetStreamState(TUINT32 StreamId, TUINT64 State) noexcept;

		// Draws. Invalid stream ids return zero and leave the graph untouched.
		HLVM_NODISCARD TUINT64 NextUInt64(TUINT32 StreamId) noexcept;

		HLVM_NODISCARD TUINT32 NextUInt32(TUINT32 StreamId) noexcept;

		HLVM_NODISCARD TINT64 NextInt64(TUINT32 StreamId) noexcept;

		// Uniform in [0, 1). Uses the top 24 bits so the result is exact in a
		// 32-bit float mantissa.
		HLVM_NODISCARD TFLOAT NextFloat01(TUINT32 StreamId) noexcept;

	private:
		struct FStream
		{
			std::string Name;
			TUINT64 Seed = 0;
			TUINT64 State = 0;
		};

		HLVM_NODISCARD bool IsValid(TUINT32 StreamId) const noexcept;

		static TUINT64 AdvanceState(TUINT64& State) noexcept;

		TUINT64 RootSeed = 0;
		std::vector<FStream> Streams;
	};
} // namespace hlvm
