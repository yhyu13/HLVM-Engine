/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestDeterminismScheduler — L2 behaviour tests for deterministic replay mode.
 * Core property: in replay mode, jobs run exactly once and in submission order.
 */

#include "Test.h"

#include "Determinism/DeterministicScheduler.h"

#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

RECORD(test_deterministic_scheduler_orders_jobs, true)
{
	hlvm::FDeterministicScheduler Scheduler;
	Scheduler.SetDeterministicMode(true);
	HLVM_TEST_EXPECT_TRUE(Scheduler.IsDeterministicMode());

	std::vector<int> Order;
	Scheduler.Submit([&Order]() { Order.push_back(1); });
	Scheduler.Submit([&Order]() { Order.push_back(2); });
	Scheduler.Submit([&Order]() { Order.push_back(3); });

	// Deterministic mode queues; nothing runs at submit time.
	HLVM_TEST_EXPECT_TRUE(Order.empty());
	HLVM_TEST_EXPECT_EQ(Scheduler.GetPendingCount(), 3u);
	HLVM_TEST_EXPECT_EQ(Scheduler.GetSubmittedCount(), 3u);
	HLVM_TEST_EXPECT_EQ(Scheduler.GetExecutedCount(), 0u);

	HLVM_TEST_EXPECT_EQ(Scheduler.ExecuteAll(), 3u);
	HLVM_TEST_EXPECT_EQ(Order.size(), 3u);
	HLVM_TEST_EXPECT_EQ(Order[0], 1);
	HLVM_TEST_EXPECT_EQ(Order[1], 2);
	HLVM_TEST_EXPECT_EQ(Order[2], 3);
	HLVM_TEST_EXPECT_EQ(Scheduler.GetExecutedCount(), 3u);
	HLVM_TEST_EXPECT_EQ(Scheduler.GetPendingCount(), 0u);
}

RECORD(test_deterministic_scheduler_nested_submit, true)
{
	hlvm::FDeterministicScheduler Scheduler;
	Scheduler.SetDeterministicMode(true);

	std::vector<int> Order;
	Scheduler.Submit([&Scheduler, &Order]() {
		Order.push_back(1);
		Scheduler.Submit([&Order]() { Order.push_back(3); });
	});
	Scheduler.Submit([&Order]() { Order.push_back(2); });

	// Sequence 1 pushes 1 and queues 3; sequence 2 runs next; queued 3 last.
	HLVM_TEST_EXPECT_EQ(Scheduler.ExecuteAll(), 3u);
	HLVM_TEST_EXPECT_EQ(Order.size(), 3u);
	HLVM_TEST_EXPECT_EQ(Order[0], 1);
	HLVM_TEST_EXPECT_EQ(Order[1], 2);
	HLVM_TEST_EXPECT_EQ(Order[2], 3);
}

RECORD(test_deterministic_scheduler_normal_mode_runs_inline, true)
{
	hlvm::FDeterministicScheduler Scheduler;
	Scheduler.SetDeterministicMode(false);
	HLVM_TEST_EXPECT_FALSE(Scheduler.IsDeterministicMode());

	int Counter = 0;
	Scheduler.Submit([&Counter]() { ++Counter; });

	HLVM_TEST_EXPECT_EQ(Counter, 1);
	HLVM_TEST_EXPECT_EQ(Scheduler.GetPendingCount(), 0u);
	HLVM_TEST_EXPECT_EQ(Scheduler.GetExecutedCount(), 1u);
	HLVM_TEST_EXPECT_EQ(Scheduler.ExecuteAll(), 0u);
}

RECORD(test_deterministic_scheduler_reset_and_global_flag, true)
{
	hlvm::FDeterministicScheduler Scheduler;
	Scheduler.SetDeterministicMode(true);
	Scheduler.Submit([]() {});
	Scheduler.Submit([]() {});
	(void)Scheduler.ExecuteAll();

	HLVM_TEST_EXPECT_EQ(Scheduler.GetSubmittedCount(), 2u);
	HLVM_TEST_EXPECT_EQ(Scheduler.GetExecutedCount(), 2u);

	Scheduler.Reset();
	HLVM_TEST_EXPECT_EQ(Scheduler.GetSubmittedCount(), 0u);
	HLVM_TEST_EXPECT_EQ(Scheduler.GetExecutedCount(), 0u);
	HLVM_TEST_EXPECT_EQ(Scheduler.GetPendingCount(), 0u);

	// Process-wide replay switch used by the simulation loop.
	hlvm::FDeterministicScheduler::SetGlobalDeterministicReplay(true);
	HLVM_TEST_EXPECT_TRUE(hlvm::FDeterministicScheduler::IsGlobalDeterministicReplay());
	hlvm::FDeterministicScheduler::SetGlobalDeterministicReplay(false);
	HLVM_TEST_EXPECT_FALSE(hlvm::FDeterministicScheduler::IsGlobalDeterministicReplay());
}
