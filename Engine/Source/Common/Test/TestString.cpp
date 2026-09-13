/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Test.h"

#include "Core/Log.h"
#include "Platform/GenericPlatformStackTrace.h"

DECLARE_LOG_CATEGORY(LogTest)

/*
	<test method>
*/
RECORD(test_string, true)
{
	HLVM_LOG(LogTest, trace, TXT("Test performance impact on different order of formatting!"));
	// SDD baseline: assert FString::Format actually substitutes correctly.
	{
		const FString baseline = FString::Format(TXT("{}"), TXT("hello"));
		HLVM_TEST_EXPECT_EQ(baseline, FString(TXT("hello")));
	}
	{
		const FStdString& StackTrace = FGenericPlatformStackTrace::GetStackTrace();
		auto			  Message = FString::Format(TXT("Ensure failed: {0}, with '{1}'"), TXT("1!=1"),
				 FString::Format(TXT("1!=1")));

		constexpr int kNumThreads = 1;
		constexpr int kNumIterations = 10;
		constexpr int kNumLoops = 1000;
		double		  time_order_big_first, time_order_small_first;
		{
			auto TestFunc = [&](double& Duration) -> bool {
				FTimer					  Timer;
				std::once_flag			  Flag;
				std::atomic<int>		  Counter{ kNumThreads };
				std::vector<std::thread> threads;
				for (int j = 0; j < kNumThreads; ++j)
				{
					threads.emplace_back([&] {
						std::call_once(Flag, [&Timer] {
							Timer.Reset();
						});
						for (int k = 0; k < kNumLoops; ++k)
						{
							const FString& msg = FString::Format(TXT("{1} at {2}:{3}\n{0}"), *StackTrace, Message,
								TXT(__FILE__), __LINE__);
						}
						if (--Counter == 0)
						{
							Duration = Timer.Mark();
						}
					});
				}

				for (std::thread& t : threads)
				{
					t.join();
				}
				HLVM_LOG(LogTest, info, TXT("test took {0:f}"), Duration);
				return true;
			};

			time_order_big_first = RunTestAndCalculateAvg(TestFunc, kNumIterations);
			HLVM_LOG(LogTest, info, TXT("order_big_first avg took {0:f}"), time_order_big_first);
		}

		{
			auto TestFunc = [&](double& Duration) -> bool {
				FTimer					  Timer;
				std::once_flag			  Flag;
				std::atomic<int>		  Counter{ kNumThreads };
				std::vector<std::thread> threads;
				for (int j = 0; j < kNumThreads; ++j)
				{
					threads.emplace_back([&] {
						std::call_once(Flag, [&Timer] {
							Timer.Reset();
						});
						for (int k = 0; k < kNumLoops; ++k)
						{
							const FString& msg = FString::Format(TXT("{0} at {1}:{2}\n{3}"), Message,
								TXT(__FILE__), __LINE__, *StackTrace);
						}
						if (--Counter == 0)
						{
							Duration = Timer.Mark();
						}
					});
				}

				for (std::thread& t : threads)
				{
					t.join();
				}
				HLVM_LOG(LogTest, info, TXT("test took {0:f}"), Duration);
				return true;
			};
			time_order_small_first = RunTestAndCalculateAvg(TestFunc, kNumIterations);
			HLVM_LOG(LogTest, info, TXT("order_small_first avg took {0:f}"), time_order_small_first);
		}

		if (time_order_big_first < time_order_small_first)
		{
			if ((time_order_small_first - time_order_big_first) / time_order_small_first <= 0.05)
			{
				HLVM_LOG(LogTest, info, TXT("difference smaller than 5%"));
			}
			else
			{
				HLVM_LOG(LogTest, info, TXT("order_big_first is faster than order_small_first"));
			}
		}
		else
		{
			if ((time_order_big_first - time_order_small_first) / time_order_big_first <= 0.05)
			{
				HLVM_LOG(LogTest, info, TXT("difference smaller than 5%"));
			}
			else
			{
				HLVM_LOG(LogTest, info, TXT("order_small_first is faster than order_big_first"));
			}
		}
	}
}

#include "Core/Name.h"

RECORD(test_name, true)
{
	HLVM_LOG(LogTest, trace, TXT("Test FName!"));

	// SDD assertions: name equality, copy ref-count invariant.
	FName name(TXT("test"));
	HLVM_TEST_EXPECT_EQ(name.ToString(), FString(TXT("test")));
	HLVM_TEST_EXPECT_GT(name.RefCount(), size_t{0});

	{
		HLVM_LOG(LogTest, info, TXT("name: {0}, ref {1}"), *name.ToString(), name.RefCount());
		// Copy should bump ref-count to 2.
		FName name2 = name;
		HLVM_TEST_EXPECT_EQ(name.RefCount(), size_t{2});
		HLVM_TEST_EXPECT_TRUE(name.ToString() == name2.ToString());

		for (int i = 0; i < 1000000; ++i)
		{
			FName name3 = name;
			if (i % 100000 == 0)
			{
				HLVM_LOG(LogTest, info, TXT("name: {0}, ref {1}"), *name.ToString(), name.RefCount());
			}
		}
		HLVM_LOG(LogTest, info, TXT("name: {0}, ref {1}"), *name.ToString(), name.RefCount());
	}
	// After all copies go out of scope, ref-count must drop back to 1.
	HLVM_TEST_EXPECT_EQ(name.RefCount(), size_t{1});
}

/*
	P0-103: Trim / Split / Join — whitespace trim set, delimiter split with
	optional empty-segment erasure, and the FString-vector Join overload.
	Split-then-join must round-trip the original string.
*/
RECORD(string_trim_split_join_test, true)
{
	// Trim family
	HLVM_TEST_EXPECT_EQ(FString(TXT("  hello \t\n")).Trim(), FString(TXT("hello")));
	HLVM_TEST_EXPECT_EQ(FString(TXT("no-trim")).Trim(), FString(TXT("no-trim")));
	HLVM_TEST_EXPECT_EQ(FString(TXT("   ")).Trim(), FString());
	HLVM_TEST_EXPECT_EQ(FString(TXT("\tleft")).TrimStart(), FString(TXT("left")));
	HLVM_TEST_EXPECT_EQ(FString(TXT("right ")).TrimEnd(), FString(TXT("right")));

	// Split + Join round-trip
	const FString Original = TXT("a,bb,,ccc");
	const std::vector<FString> Parts = Original.Split(TXT(','));
	HLVM_TEST_EXPECT_EQ(Parts.size(), size_t{ 3 });
	HLVM_TEST_EXPECT_EQ(FString::Join(Parts, TXT(',')), FString(TXT("a,bb,ccc")));

	const std::vector<FString> PartsKeep = Original.Split(TXT(','), false);
	HLVM_TEST_EXPECT_EQ(PartsKeep.size(), size_t{ 4 });
	HLVM_TEST_EXPECT_EQ(FString::Join(PartsKeep, TXT(',')), Original);

	// No delimiter present
	const std::vector<FString> Single = FString(TXT("solo")).Split(TXT(','));
	HLVM_TEST_EXPECT_EQ(Single.size(), size_t{ 1 });
	HLVM_TEST_EXPECT_EQ(Single[0], FString(TXT("solo")));
}
