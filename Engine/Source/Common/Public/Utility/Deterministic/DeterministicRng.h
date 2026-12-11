/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FDeterministicRng — per-frame seed derivation for reproducible rendering.
 *
 * The goal: given the same base seed and the same frame index, the derived
 * per-frame seed is identical across runs, processes, machines, and platforms.
 *
 * The derivation uses the splitmix64 finalizer (Vigna 2014). It is a single
 * 64-bit integer hash with full avalanche, used here as an in-lineable
 * constexpr. Reference: https://xorshift.di.unimi.it/splitmix64.c
 *
 * No state, no allocation, no thread safety concerns beyond the fact that
 * `DeriveSeed` is a pure function. Caller is responsible for wiring it to
 * the engine's RNG (random number generators in shaders, SSAO blue noise,
 * GI path-trace bounce selection, etc.) when `r_DeterministicSeed != 0`.
 */

#pragma once

#include <cmath>

#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"  // for TUINT64

namespace hlvm
{
	class FDeterministicRng
	{
	public:
		/**
		 * Derive a per-frame seed from a base seed and a frame index.
		 *
		 * Contract:
		 *   DeriveSeed(s, n) == DeriveSeed(s, n)            (deterministic)
		 *   DeriveSeed(s, n) != DeriveSeed(s, n+1)          (changing frames change seeds)
		 *   DeriveSeed(s, n) != DeriveSeed(s+1, n)          (changing base changes seeds)
		 *
		 * Implementation: splitmix64 finalizer applied to `frame_index`, then
		 * XOR-folded with `base_seed`. Returns a 64-bit unsigned value suitable
		 * for use as a PCG / xoshiro / shader-noise seed.
		 */
		static constexpr TUINT64 DeriveSeed(TUINT64 BaseSeed, TUINT64 FrameIndex) noexcept
		{
			// splitmix64 finalizer (Vigna 2014).
			TUINT64 Z = FrameIndex + UINT64_C(0x9E3779B97F4A7C15);
			Z = (Z ^ (Z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
			Z = (Z ^ (Z >> 27)) * UINT64_C(0x94D049BB133111EB);
			Z = Z ^ (Z >> 31);

			// XOR-fold with base seed so changing the base also changes output.
			return Z ^ (BaseSeed * UINT64_C(0x2545F4914F6CDD1D));
		}

		/**
		 * Hash a stream name with FNV-1a 64.
		 *
		 * Names are the stable public key for a named RNG stream; hashing turns
		 * an arbitrary name into a fixed 64-bit value that can seed derivation.
		 * FNV-1a is used because it is a small, dependency-free, in-lineable
		 * constexpr, and the hash itself is never exposed as a security
		 * primitive.
		 *
		 * Contract:
		 *   HashName("gameplay") == HashName("gameplay")   (deterministic)
		 *   HashName("a") != HashName("b") for the names in use
		 *   HashName(nullptr) == FNV-1a offset basis       (empty input)
		 */
		static constexpr TUINT64 HashName(const char* Name) noexcept
		{
			TUINT64 Hash = UINT64_C(0xCBF29CE484222325);
			if (Name != nullptr)
			{
				for (const char* Cursor = Name; *Cursor != '\0'; ++Cursor)
				{
					// Cast through unsigned char so the byte value is canonical
					// on platforms where plain char is signed.
					Hash ^= static_cast<TUINT64>(static_cast<TUINT8>(static_cast<unsigned char>(*Cursor)));
					Hash *= UINT64_C(0x100000001B3);
				}
			}
			return Hash;
		}

		/**
		 * Derive the 64-bit seed of a named stream from one root seed.
		 *
		 * The root seed and the name both feed the derivation, so two runs with
		 * the same root seed get the same stream seeds, and changing either the
		 * root seed or the name changes the stream. The result is suitable as
		 * the initial state of a splitmix64/xoshiro/PCG stream.
		 */
		static constexpr TUINT64 DeriveStreamSeed(TUINT64 RootSeed, const char* StreamName) noexcept
		{
			return DeriveSeed(RootSeed, HashName(StreamName));
		}
	};
} // namespace hlvm
