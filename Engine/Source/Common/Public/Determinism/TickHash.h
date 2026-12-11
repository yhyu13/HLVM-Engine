/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FTickHasher / FTickHashChain — per-tick 64-bit world-state hash.
 *
 * A tick hash answers one question cheaply: "did two runs of the same tick
 * reach the same state?" The hasher is an FNV-1a 64 accumulator with explicit
 * little-endian integer folding, so the byte stream is the same on every
 * platform. The chain folds the per-tick state hash with the tick index and
 * the previous hash, so a divergence propagates to every later tick.
 *
 * Cost: one multiply and one XOR per 8 bytes folded. A 1000-entity tick with a
 * handful of fields per entity is comfortably below the 50 us budget; callers
 * should fold scalars with CombineUInt64/CombineFloat and blobs with
 * CombineBytes rather than formatting strings.
 *
 * Determinism contract:
 *   - Same fold sequence -> same hash (integer-only transition).
 *   - A changed field changes the hash at the first tick where it is folded.
 *   - FTickHashChain::Advance() over the same state-hash stream produces the
 *     same chain on every run.
 */

#pragma once

#include <cmath>

#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"

namespace hlvm
{
	class FTickHasher
	{
	public:
		static constexpr TUINT64 kOffsetBasis = UINT64_C(0xCBF29CE484222325);
		static constexpr TUINT64 kFnvPrime = UINT64_C(0x100000001B3);

		FTickHasher() noexcept = default;

		explicit FTickHasher(TUINT64 InSeed) noexcept;

		// Reset to the FNV offset basis, folded with an optional seed.
		void Reset(TUINT64 InSeed = 0) noexcept;

		// Fold raw bytes in the order given. The caller owns canonical layout:
		// use the typed combiners below for integers and floats.
		void CombineBytes(const void* Data, TSIZE Size) noexcept;

		// Fold integers as fixed little-endian bytes so the result does not
		// depend on host endianness.
		void CombineUInt64(TUINT64 Value) noexcept;

		void CombineInt64(TINT64 Value) noexcept;

		void CombineUInt32(TUINT32 Value) noexcept;

		// Fold a float by its IEEE-754 bit pattern. Requires 32-bit float,
		// which the engine's TFP32 definition guarantees.
		void CombineFloat(TFLOAT Value) noexcept;

		HLVM_NODISCARD TUINT64 Finish() const noexcept;

	private:
		TUINT64 Hash = kOffsetBasis;
	};

	// Mix (root seed, tick index, state hash) into one 64-bit value using the
	// splitmix64 finalizer.
	HLVM_NODISCARD TUINT64 MixTickHash(TUINT64 RootSeed, TUINT64 TickIndex,
		TUINT64 StateHash) noexcept;

	class FTickHashChain
	{
	public:
		FTickHashChain() noexcept = default;

		explicit FTickHashChain(TUINT64 InRootSeed) noexcept;

		void Reset(TUINT64 InRootSeed) noexcept;

		// Fold one tick's state hash into the chain. Returns the tick hash.
		TUINT64 Advance(TUINT64 TickIndex, TUINT64 StateHash) noexcept;

		HLVM_NODISCARD TUINT64 GetLastHash() const noexcept;

		HLVM_NODISCARD TUINT64 GetRootSeed() const noexcept;

	private:
		TUINT64 RootSeed = 0;
		TUINT64 LastHash = 0;
	};
} // namespace hlvm
