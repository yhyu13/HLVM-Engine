/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestEcsCore - L2 behaviour tests for the minimal archetype ECS.
 *
 * Covered properties:
 *   - generational handles reject stale references after slot reuse;
 *   - SoA component columns are contiguous and shared across entities;
 *   - queries return matching entities in stable ascending handle order;
 *   - adding/removing components migrates entities between archetypes;
 *   - ForEach visits in the same order as Query.
 *
 * Headless: no device, no files, no wall clock.
 */

#include "Test.h"

#include "Ecs/EcsComponents.h"
#include "Ecs/EcsWorld.h"

#include <cmath>
#include <cstddef>
#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

namespace
{
	hlvm::FEntity CreateTransform(hlvm::FEcsWorld& World, TFP32 X)
	{
		const hlvm::FEntity Entity = World.CreateEntity();
		hlvm::FTransformComponent Transform;
		Transform.Position = hlvm::FEcsVec3(X, 0.0F, 0.0F);
		World.AddComponent<hlvm::FTransformComponent>(Entity, Transform);
		return Entity;
	}
} // namespace

RECORD(test_ecs_generational_handles, true)
{
	hlvm::FEcsWorld World;
	hlvm::RegisterBuiltinEcsComponents(World);

	const hlvm::FEntity First = World.CreateEntity();
	HLVM_TEST_EXPECT_TRUE(First.IsValid());
	HLVM_TEST_EXPECT_TRUE(World.IsAlive(First));
	const TUINT32 FirstGeneration = First.Generation;
	HLVM_TEST_EXPECT_EQ(World.GetEntityCount(), static_cast<TSIZE>(1));

	HLVM_TEST_EXPECT_TRUE(World.DestroyEntity(First));
	HLVM_TEST_EXPECT_FALSE(World.IsAlive(First));
	HLVM_TEST_EXPECT_FALSE(World.DestroyEntity(First));
	HLVM_TEST_EXPECT_EQ(World.GetEntityCount(), static_cast<TSIZE>(0));

	// A destroyed slot is recycled with a new generation; the stale handle
	// must not alias the new occupant.
	const hlvm::FEntity Reused = World.CreateEntity();
	HLVM_TEST_EXPECT_EQ(Reused.Index, First.Index);
	HLVM_TEST_EXPECT_EQ(Reused.Generation, FirstGeneration + 1u);
	HLVM_TEST_EXPECT_FALSE(World.IsAlive(First));
	HLVM_TEST_EXPECT_TRUE(World.IsAlive(Reused));

	HLVM_LOG(LogTest, info, TXT("ecs generational: slot={} oldGen={} newGen={}"),
		First.Index, FirstGeneration, Reused.Generation);
}

RECORD(test_ecs_soa_columns_are_contiguous, true)
{
	hlvm::FEcsWorld World;
	hlvm::RegisterBuiltinEcsComponents(World);

	std::vector<hlvm::FEntity> Entities;
	for (int Index = 0; Index < 4; ++Index)
	{
		Entities.push_back(CreateTransform(World, static_cast<TFP32>(Index)));
	}

	const auto* Column = World.GetColumnValues<hlvm::FTransformComponent>(Entities[0]);
	HLVM_TEST_EXPECT_NE(Column, nullptr);
	if (Column != nullptr)
	{
		HLVM_TEST_EXPECT_EQ(Column->size(), static_cast<std::size_t>(4));
		HLVM_TEST_EXPECT_TRUE(Column->data() == &(*Column)[0]);
		// Vector storage is contiguous, so adjacent elements are adjacent in
		// memory: this is the SoA property the storage guarantees.
		HLVM_TEST_EXPECT_TRUE(Column->data() + 1 == &(*Column)[1]);
		// Every entity with the same signature points at the same column.
		HLVM_TEST_EXPECT_EQ(World.GetColumnValues<hlvm::FTransformComponent>(Entities[3]), Column);
	}

	hlvm::FTransformComponent* Mutable = World.GetComponent<hlvm::FTransformComponent>(Entities[2]);
	HLVM_TEST_EXPECT_NE(Mutable, nullptr);
	if (Mutable != nullptr)
	{
		Mutable->Position = hlvm::FEcsVec3(20.0F, 30.0F, 40.0F);
	}
	const hlvm::FTransformComponent* ReadBack = World.GetComponent<hlvm::FTransformComponent>(Entities[2]);
	HLVM_TEST_EXPECT_NE(ReadBack, nullptr);
	if (ReadBack != nullptr)
	{
		HLVM_TEST_EXPECT_TRUE(ReadBack->Position == hlvm::FEcsVec3(20.0F, 30.0F, 40.0F));
	}

	HLVM_LOG(LogTest, info, TXT("ecs SoA: transform column size={}"),
		Column != nullptr ? static_cast<TUINT64>(Column->size()) : static_cast<TUINT64>(0));
}

RECORD(test_ecs_query_stable_order, true)
{
	hlvm::FEcsWorld World;
	hlvm::RegisterBuiltinEcsComponents(World);

	std::vector<hlvm::FEntity> Created;
	for (int Index = 0; Index < 5; ++Index)
	{
		Created.push_back(CreateTransform(World, static_cast<TFP32>(Index)));
	}

	std::vector<hlvm::FEntity> Matches = World.Query<hlvm::FTransformComponent>();
	HLVM_TEST_EXPECT_EQ(Matches.size(), static_cast<std::size_t>(5));
	for (std::size_t Index = 0; Index < Matches.size(); ++Index)
	{
		HLVM_TEST_EXPECT_EQ(Matches[Index].Index, static_cast<TUINT32>(Index));
	}

	// Destroy a middle entity and recycle its slot. The new entity has the
	// same index but a new generation, and the query must still be sorted.
	HLVM_TEST_EXPECT_TRUE(World.DestroyEntity(Created[2]));
	const hlvm::FEntity Reused = World.CreateEntity();
	HLVM_TEST_EXPECT_EQ(Reused.Index, Created[2].Index);
	HLVM_TEST_EXPECT_NE(Reused.Generation, Created[2].Generation);
	hlvm::FTransformComponent Transform;
	Transform.Position = hlvm::FEcsVec3(100.0F, 0.0F, 0.0F);
	HLVM_TEST_EXPECT_TRUE(World.AddComponent<hlvm::FTransformComponent>(Reused, Transform));

	Matches = World.Query<hlvm::FTransformComponent>();
	HLVM_TEST_EXPECT_EQ(Matches.size(), static_cast<std::size_t>(5));
	for (std::size_t Index = 1; Index < Matches.size(); ++Index)
	{
		HLVM_TEST_EXPECT_LT(Matches[Index - 1].Index, Matches[Index].Index);
	}
	HLVM_TEST_EXPECT_FALSE(Matches[2] == Created[2]);
	HLVM_TEST_EXPECT_TRUE(Matches[2] == Reused);

	HLVM_LOG(LogTest, info, TXT("ecs stable query order: {} entities, indices {}..{}"),
		static_cast<TUINT64>(Matches.size()),
		Matches.front().Index,
		Matches.back().Index);
}

RECORD(test_ecs_component_migration, true)
{
	hlvm::FEcsWorld World;
	hlvm::RegisterBuiltinEcsComponents(World);

	const hlvm::FEntity EntityA = CreateTransform(World, 1.0F);
	const hlvm::FEntity EntityB = CreateTransform(World, 2.0F);

	hlvm::FVelocityComponent Velocity;
	Velocity.Linear = hlvm::FEcsVec3(0.5F, 0.0F, 0.0F);
	HLVM_TEST_EXPECT_TRUE(World.AddComponent<hlvm::FVelocityComponent>(EntityA, Velocity));

	HLVM_TEST_EXPECT_TRUE(World.HasComponent<hlvm::FTransformComponent>(EntityA));
	HLVM_TEST_EXPECT_TRUE(World.HasComponent<hlvm::FVelocityComponent>(EntityA));
	HLVM_TEST_EXPECT_FALSE(World.HasComponent<hlvm::FVelocityComponent>(EntityB));
	HLVM_TEST_EXPECT_EQ(World.Query<hlvm::FTransformComponent>().size(), static_cast<std::size_t>(2));
	HLVM_TEST_EXPECT_EQ(World.Query<hlvm::FVelocityComponent>().size(), static_cast<std::size_t>(1));

	// Removing one component moves the entity back to a smaller archetype
	// while preserving its other components.
	HLVM_TEST_EXPECT_TRUE(World.RemoveComponent<hlvm::FTransformComponent>(EntityA));
	HLVM_TEST_EXPECT_FALSE(World.HasComponent<hlvm::FTransformComponent>(EntityA));
	HLVM_TEST_EXPECT_TRUE(World.HasComponent<hlvm::FVelocityComponent>(EntityA));
	HLVM_TEST_EXPECT_TRUE(World.IsAlive(EntityA));
	HLVM_TEST_EXPECT_EQ(World.CountWith<hlvm::FTransformComponent>(), static_cast<TSIZE>(1));
	HLVM_TEST_EXPECT_EQ(World.CountWith<hlvm::FVelocityComponent>(), static_cast<TSIZE>(1));

	const std::vector<hlvm::FEntity> TransformEntities = World.Query<hlvm::FTransformComponent>();
	HLVM_TEST_EXPECT_EQ(TransformEntities.size(), static_cast<std::size_t>(1));
	HLVM_TEST_EXPECT_TRUE(TransformEntities[0] == EntityB);

	HLVM_LOG(LogTest, info, TXT("ecs migration: transform={} velocity={}"),
		World.CountWith<hlvm::FTransformComponent>(),
		World.CountWith<hlvm::FVelocityComponent>());
}

RECORD(test_ecs_foreach_mutates_in_stable_order, true)
{
	hlvm::FEcsWorld World;
	hlvm::RegisterBuiltinEcsComponents(World);

	for (int Index = 0; Index < 3; ++Index)
	{
		(void)CreateTransform(World, static_cast<TFP32>(Index));
	}

	std::vector<TUINT32> Visited;
	World.ForEach<hlvm::FTransformComponent>(
		[&Visited](hlvm::FEntity Entity, hlvm::FTransformComponent& Transform) {
			Visited.push_back(Entity.Index);
			Transform.Position.X = Transform.Position.X + 10.0F;
		});

	HLVM_TEST_EXPECT_EQ(Visited.size(), static_cast<std::size_t>(3));
	for (std::size_t Index = 0; Index < Visited.size(); ++Index)
	{
		HLVM_TEST_EXPECT_EQ(Visited[Index], static_cast<TUINT32>(Index));
	}

	const std::vector<hlvm::FEntity> Order = World.Query<hlvm::FTransformComponent>();
	for (std::size_t Index = 0; Index < Order.size(); ++Index)
	{
		const hlvm::FTransformComponent* Transform = World.GetComponent<hlvm::FTransformComponent>(Order[Index]);
		HLVM_TEST_EXPECT_NE(Transform, nullptr);
		if (Transform != nullptr)
		{
			HLVM_TEST_EXPECT_NEAR(Transform->Position.X, static_cast<TFP32>(Index) + 10.0F, 1e-6F);
		}
	}

	HLVM_LOG(LogTest, info, TXT("ecs ForEach visited {} entities in ascending handle order"),
		static_cast<TUINT64>(Visited.size()));
}
