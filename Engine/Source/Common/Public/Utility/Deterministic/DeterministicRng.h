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

#include "Platform/PlatformDefinition.h"  // for TUINT64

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
	};
} // namespace hlvm
