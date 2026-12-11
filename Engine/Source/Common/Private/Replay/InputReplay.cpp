/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Replay/InputReplay.h"

namespace hlvm
{
	TUINT64 ComputeInputStateHash(const FReplayInputFrame& Frame) noexcept
	{
		FTickHasher Hasher;
		Hasher.CombineUInt64(Frame.FrameIndex);
		Hasher.CombineFloat(Frame.MoveX);
		Hasher.CombineFloat(Frame.MoveY);
		Hasher.CombineFloat(Frame.LookX);
		Hasher.CombineFloat(Frame.LookY);
		Hasher.CombineUInt32(Frame.ButtonMask);
		Hasher.CombineUInt32(Frame.ActionMask);
		return Hasher.Finish();
	}

	void FInputRecorder::Reset(TUINT64 InRootSeed) noexcept
	{
		this->RootSeed = InRootSeed;
		Chain.Reset(InRootSeed);
		Frames.clear();
		FrameChecksums.clear();
	}

	TUINT64 FInputRecorder::RecordFrame(const FReplayInputFrame& Frame)
	{
		const TUINT64 StateHash = ComputeInputStateHash(Frame);
		Frames.push_back(Frame);
		const TUINT64 Check = Chain.Advance(Frame.FrameIndex, StateHash);
		FrameChecksums.push_back(Check);
		return Check;
	}

	TUINT64 FInputRecorder::GetRootSeed() const noexcept
	{
		return RootSeed;
	}

	TUINT64 FInputRecorder::GetFrameCount() const noexcept
	{
		return static_cast<TUINT64>(Frames.size());
	}

	const TVector<FReplayInputFrame>& FInputRecorder::GetFrames() const noexcept
	{
		return Frames;
	}

	const TVector<TUINT64>& FInputRecorder::GetFrameChecksums() const noexcept
	{
		return FrameChecksums;
	}

	TUINT64 FInputRecorder::GetFinalChecksum() const noexcept
	{
		if (FrameChecksums.empty())
		{
			return 0;
		}
		return FrameChecksums.back();
	}

	FInputReplayResult FInputPlayback::Replay(const TVector<FReplayInputFrame>& Frames,
		const TVector<TUINT64>& ExpectedChecksums, TUINT64 RootSeed)
	{
		TVector<TUINT64> ProducedChecksums;
		TUINT64			 FinalChecksum = 0;
		return ReplayAndCollect(Frames, ExpectedChecksums, RootSeed, ProducedChecksums, FinalChecksum);
	}

	FInputReplayResult FInputPlayback::ReplayAndCollect(const TVector<FReplayInputFrame>& Frames,
		const TVector<TUINT64>& ExpectedChecksums, TUINT64 RootSeed,
		TVector<TUINT64>& OutChecksums, TUINT64& OutFinalChecksum)
	{
		FInputReplayResult Result;
		OutChecksums.clear();

		FTickHashChain Chain(RootSeed);
		for (size_t Index = 0; Index < Frames.size(); ++Index)
		{
			const TUINT64 StateHash = ComputeInputStateHash(Frames[Index]);
			const TUINT64 Check = Chain.Advance(Frames[Index].FrameIndex, StateHash);
			OutChecksums.push_back(Check);

			if (Index < ExpectedChecksums.size() && ExpectedChecksums[Index] != Check)
			{
				if (Result.bMatched)
				{
					Result.bMatched = false;
					Result.FirstDivergentFrame = Frames[Index].FrameIndex;
					Result.ExpectedChecksum = ExpectedChecksums[Index];
					Result.ActualChecksum = Check;
				}
			}
		}

		if (ExpectedChecksums.size() < Frames.size() && Result.bMatched)
		{
			Result.bMatched = false;
			Result.FirstDivergentFrame = Frames[ExpectedChecksums.size()].FrameIndex;
			Result.ExpectedChecksum = kNoReplayDivergence;
			Result.ActualChecksum = OutChecksums[ExpectedChecksums.size()];
		}
		else if (ExpectedChecksums.size() > Frames.size() && Result.bMatched)
		{
			Result.bMatched = false;
			Result.FirstDivergentFrame = static_cast<TUINT64>(Frames.size());
			Result.ExpectedChecksum = ExpectedChecksums[Frames.size()];
			Result.ActualChecksum = kNoReplayDivergence;
		}

		OutFinalChecksum = Chain.GetLastHash();
		Result.ReplayedFinalChecksum = OutFinalChecksum;
		return Result;
	}
} // namespace hlvm
