/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Determinism/RngStreamGraph.h"

#include <bit>
#include <string>

namespace hlvm
{
	FRngStreamGraph::FRngStreamGraph(TUINT64 InRootSeed) noexcept
	{
		Reset(InRootSeed);
	}

	void FRngStreamGraph::Reset(TUINT64 InRootSeed) noexcept
	{
		Streams.clear();
		RootSeed = InRootSeed;
	}

	TUINT64 FRngStreamGraph::GetRootSeed() const noexcept
	{
		return RootSeed;
	}

	TUINT32 FRngStreamGraph::CreateStream(const char* InName)
	{
		if (InName == nullptr || InName[0] == '\0')
		{
			return kInvalidStream;
		}

		const TUINT32 Existing = FindStream(InName);
		if (Existing != kInvalidStream)
		{
			return Existing;
		}

		FStream NewStream;
		NewStream.Name = InName;
		NewStream.Seed = FDeterministicRng::DeriveStreamSeed(RootSeed, InName);
		NewStream.State = NewStream.Seed;
		Streams.push_back(NewStream);

		return static_cast<TUINT32>(Streams.size() - 1u);
	}

	TUINT32 FRngStreamGraph::FindStream(const char* InName) const noexcept
	{
		if (InName == nullptr)
		{
			return kInvalidStream;
		}

		for (TSIZE Index = 0; Index < Streams.size(); ++Index)
		{
			if (Streams[Index].Name == InName)
			{
				return static_cast<TUINT32>(Index);
			}
		}
		return kInvalidStream;
	}

	TUINT32 FRngStreamGraph::GetStreamCount() const noexcept
	{
		return static_cast<TUINT32>(Streams.size());
	}

	const char* FRngStreamGraph::GetStreamName(TUINT32 StreamId) const noexcept
	{
		if (!IsValid(StreamId))
		{
			return "";
		}
		return Streams[StreamId].Name.c_str();
	}

	TUINT64 FRngStreamGraph::GetStreamSeed(TUINT32 StreamId) const noexcept
	{
		if (!IsValid(StreamId))
		{
			return 0;
		}
		return Streams[StreamId].Seed;
	}

	TUINT64 FRngStreamGraph::GetStreamState(TUINT32 StreamId) const noexcept
	{
		if (!IsValid(StreamId))
		{
			return 0;
		}
		return Streams[StreamId].State;
	}

	void FRngStreamGraph::SetStreamState(TUINT32 StreamId, TUINT64 State) noexcept
	{
		if (IsValid(StreamId))
		{
			Streams[StreamId].State = State;
		}
	}

	TUINT64 FRngStreamGraph::NextUInt64(TUINT32 StreamId) noexcept
	{
		if (!IsValid(StreamId))
		{
			return 0;
		}
		return AdvanceState(Streams[StreamId].State);
	}

	TUINT32 FRngStreamGraph::NextUInt32(TUINT32 StreamId) noexcept
	{
		return static_cast<TUINT32>(NextUInt64(StreamId) >> 32u);
	}

	TINT64 FRngStreamGraph::NextInt64(TUINT32 StreamId) noexcept
	{
		return std::bit_cast<TINT64>(NextUInt64(StreamId));
	}

	TFLOAT FRngStreamGraph::NextFloat01(TUINT32 StreamId) noexcept
	{
		// Top 24 bits are exactly representable in a 32-bit float mantissa.
		const TUINT64 Value24 = NextUInt64(StreamId) >> 40u;
		return static_cast<TFLOAT>(Value24) * (1.0F / 16777216.0F);
	}

	bool FRngStreamGraph::IsValid(TUINT32 StreamId) const noexcept
	{
		return static_cast<TSIZE>(StreamId) < Streams.size();
	}

	TUINT64 FRngStreamGraph::AdvanceState(TUINT64& State) noexcept
	{
		State += UINT64_C(0x9E3779B97F4A7C15);
		TUINT64 Z = State;
		Z = (Z ^ (Z >> 30u)) * UINT64_C(0xBF58476D1CE4E5B9);
		Z = (Z ^ (Z >> 27u)) * UINT64_C(0x94D049BB133111EB);
		return Z ^ (Z >> 31u);
	}
} // namespace hlvm
