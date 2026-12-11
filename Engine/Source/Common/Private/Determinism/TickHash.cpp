/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Determinism/TickHash.h"

#include <bit>

namespace hlvm
{
	FTickHasher::FTickHasher(TUINT64 InSeed) noexcept
	{
		Reset(InSeed);
	}

	void FTickHasher::Reset(TUINT64 InSeed) noexcept
	{
		Hash = kOffsetBasis ^ InSeed;
	}

	void FTickHasher::CombineBytes(const void* Data, TSIZE Size) noexcept
	{
		if (Data == nullptr || Size == 0u)
		{
			return;
		}

		const auto* Bytes = static_cast<const TUINT8*>(Data);
		for (TSIZE Index = 0; Index < Size; ++Index)
		{
			Hash ^= static_cast<TUINT64>(Bytes[Index]);
			Hash *= kFnvPrime;
		}
	}

	void FTickHasher::CombineUInt64(TUINT64 Value) noexcept
	{
		// Fold in fixed little-endian order so the hash is endian-independent.
		for (TUINT32 Shift = 0u; Shift < 64u; Shift += 8u)
		{
			Hash ^= (Value >> Shift) & UINT64_C(0xFF);
			Hash *= kFnvPrime;
		}
	}

	void FTickHasher::CombineInt64(TINT64 Value) noexcept
	{
		CombineUInt64(std::bit_cast<TUINT64>(Value));
	}

	void FTickHasher::CombineUInt32(TUINT32 Value) noexcept
	{
		CombineUInt64(static_cast<TUINT64>(Value));
	}

	void FTickHasher::CombineFloat(TFLOAT Value) noexcept
	{
		static_assert(sizeof(TFLOAT) == sizeof(TUINT32), "CombineFloat requires a 32-bit float");
		CombineUInt32(std::bit_cast<TUINT32>(Value));
	}

	TUINT64 FTickHasher::Finish() const noexcept
	{
		return Hash;
	}

	TUINT64 MixTickHash(TUINT64 RootSeed, TUINT64 TickIndex, TUINT64 StateHash) noexcept
	{
		TUINT64 Z = RootSeed ^ (TickIndex * UINT64_C(0x9E3779B97F4A7C15)) ^ StateHash;
		Z += UINT64_C(0x9E3779B97F4A7C15);
		Z = (Z ^ (Z >> 30u)) * UINT64_C(0xBF58476D1CE4E5B9);
		Z = (Z ^ (Z >> 27u)) * UINT64_C(0x94D049BB133111EB);
		return Z ^ (Z >> 31u);
	}

	FTickHashChain::FTickHashChain(TUINT64 InRootSeed) noexcept
	{
		Reset(InRootSeed);
	}

	void FTickHashChain::Reset(TUINT64 InRootSeed) noexcept
	{
		RootSeed = InRootSeed;
		LastHash = 0;
	}

	TUINT64 FTickHashChain::Advance(TUINT64 TickIndex, TUINT64 StateHash) noexcept
	{
		LastHash = MixTickHash(RootSeed ^ LastHash, TickIndex, StateHash);
		return LastHash;
	}

	TUINT64 FTickHashChain::GetLastHash() const noexcept
	{
		return LastHash;
	}

	TUINT64 FTickHashChain::GetRootSeed() const noexcept
	{
		return RootSeed;
	}
} // namespace hlvm
