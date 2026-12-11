/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestPrefabInstantiate - L2 behaviour tests for the text prefab format.
 *
 * Covered properties:
 *   - a valid prefab instantiates the expected entity and component counts;
 *   - two instantiations of the same text produce identical handles in the
 *     same file order (deterministic);
 *   - component values round-trip through the parser;
 *   - malformed text fails cleanly and leaves the world untouched.
 *
 * Headless: no device, no files.
 */

#include "Test.h"

#include "Ecs/EcsComponents.h"
#include "Ecs/EcsWorld.h"
#include "Ecs/Prefab.h"

#include <cstddef>
#include <string>
#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

namespace
{
	const char* PrefabText()
	{
		return R"prefab(
# Minimal two-entity prefab.
entity Player {
    transform position=(1, 2, 3) rotation=(0, 0, 0) scale=(1, 1, 1)
    health current=100 max=120
}
entity Enemy {
    transform position=(5, 0, 0)
    velocity linear=(-1, 0, 0)
    health current=50 max=50
}
)prefab";
	}
} // namespace

RECORD(test_prefab_instantiates_expected_counts, true)
{
	hlvm::FEcsWorld World;
	const hlvm::FPrefabInstantiateResult Result = hlvm::InstantiatePrefabText(World, PrefabText());

	HLVM_TEST_EXPECT_TRUE(Result.bSuccess);
	HLVM_TEST_EXPECT_TRUE(Result.Error.empty());
	HLVM_TEST_EXPECT_EQ(Result.GetEntityCount(), static_cast<TSIZE>(2));
	HLVM_TEST_EXPECT_EQ(World.GetEntityCount(), static_cast<TSIZE>(2));

	// File order determines handle order.
	HLVM_TEST_EXPECT_EQ(Result.Entities[0].Entity.Index, static_cast<TUINT32>(0));
	HLVM_TEST_EXPECT_EQ(Result.Entities[1].Entity.Index, static_cast<TUINT32>(1));
	HLVM_TEST_EXPECT_TRUE(Result.Entities[0].Name == "Player");
	HLVM_TEST_EXPECT_TRUE(Result.Entities[1].Name == "Enemy");

	HLVM_TEST_EXPECT_EQ(World.CountWith<hlvm::FTransformComponent>(), static_cast<TSIZE>(2));
	HLVM_TEST_EXPECT_EQ(World.CountWith<hlvm::FHealthComponent>(), static_cast<TSIZE>(2));
	HLVM_TEST_EXPECT_EQ(World.CountWith<hlvm::FVelocityComponent>(), static_cast<TSIZE>(1));
	HLVM_TEST_EXPECT_EQ(World.CountWith<hlvm::FNameComponent>(), static_cast<TSIZE>(2));

	const hlvm::FTransformComponent* PlayerTransform =
		World.GetComponent<hlvm::FTransformComponent>(Result.Entities[0].Entity);
	HLVM_TEST_EXPECT_NE(PlayerTransform, nullptr);
	if (PlayerTransform != nullptr)
	{
		HLVM_TEST_EXPECT_TRUE(PlayerTransform->Position == hlvm::FEcsVec3(1.0F, 2.0F, 3.0F));
		HLVM_TEST_EXPECT_TRUE(PlayerTransform->Scale == hlvm::FEcsVec3(1.0F, 1.0F, 1.0F));
	}

	const hlvm::FVelocityComponent* EnemyVelocity =
		World.GetComponent<hlvm::FVelocityComponent>(Result.Entities[1].Entity);
	HLVM_TEST_EXPECT_NE(EnemyVelocity, nullptr);
	if (EnemyVelocity != nullptr)
	{
		HLVM_TEST_EXPECT_TRUE(EnemyVelocity->Linear == hlvm::FEcsVec3(-1.0F, 0.0F, 0.0F));
	}

	const hlvm::FHealthComponent* PlayerHealth =
		World.GetComponent<hlvm::FHealthComponent>(Result.Entities[0].Entity);
	HLVM_TEST_EXPECT_NE(PlayerHealth, nullptr);
	if (PlayerHealth != nullptr)
	{
		HLVM_TEST_EXPECT_EQ(PlayerHealth->Current, 100);
		HLVM_TEST_EXPECT_EQ(PlayerHealth->Max, 120);
	}

	// Query order matches the instantiation order (stable ascending handles).
	const std::vector<hlvm::FEntity> Transforms = World.Query<hlvm::FTransformComponent>();
	HLVM_TEST_EXPECT_EQ(Transforms.size(), static_cast<std::size_t>(2));
	HLVM_TEST_EXPECT_TRUE(Transforms[0] == Result.Entities[0].Entity);
	HLVM_TEST_EXPECT_TRUE(Transforms[1] == Result.Entities[1].Entity);

	HLVM_LOG(LogTest, info, TXT("prefab: entities={} transform={} health={} velocity={}"),
		static_cast<TUINT64>(Result.GetEntityCount()),
		World.CountWith<hlvm::FTransformComponent>(),
		World.CountWith<hlvm::FHealthComponent>(),
		World.CountWith<hlvm::FVelocityComponent>());
}

RECORD(test_prefab_instantiation_is_deterministic, true)
{
	hlvm::FEcsWorld WorldA;
	hlvm::FEcsWorld WorldB;

	const hlvm::FPrefabInstantiateResult ResultA = hlvm::InstantiatePrefabText(WorldA, PrefabText());
	const hlvm::FPrefabInstantiateResult ResultB = hlvm::InstantiatePrefabText(WorldB, PrefabText());

	HLVM_TEST_EXPECT_TRUE(ResultA.bSuccess);
	HLVM_TEST_EXPECT_TRUE(ResultB.bSuccess);
	HLVM_TEST_EXPECT_EQ(ResultA.GetEntityCount(), ResultB.GetEntityCount());

	for (std::size_t Index = 0; Index < ResultA.Entities.size(); ++Index)
	{
		HLVM_TEST_EXPECT_TRUE(ResultA.Entities[Index].Entity == ResultB.Entities[Index].Entity);
		HLVM_TEST_EXPECT_EQ(ResultA.Entities[Index].Entity.Index, static_cast<TUINT32>(Index));
		HLVM_TEST_EXPECT_TRUE(ResultA.Entities[Index].Name == ResultB.Entities[Index].Name);
	}

	const std::vector<hlvm::FEntity> OrderA = WorldA.Query<hlvm::FTransformComponent>();
	const std::vector<hlvm::FEntity> OrderB = WorldB.Query<hlvm::FTransformComponent>();
	HLVM_TEST_EXPECT_EQ(OrderA.size(), OrderB.size());
	for (std::size_t Index = 0; Index < OrderA.size(); ++Index)
	{
		HLVM_TEST_EXPECT_TRUE(OrderA[Index] == OrderB[Index]);
	}

	HLVM_LOG(LogTest, info, TXT("prefab deterministic: {} entities, identical handles"),
		static_cast<TUINT64>(ResultA.GetEntityCount()));
}

RECORD(test_prefab_malformed_is_rejected_without_mutation, true)
{
	hlvm::FEcsWorld World;

	const hlvm::FPrefabDocument UnknownComponent =
		hlvm::ParsePrefabText("entity Broken { mystery foo=1 }");
	HLVM_TEST_EXPECT_FALSE(UnknownComponent.bSuccess);
	HLVM_TEST_EXPECT_TRUE(!UnknownComponent.Error.empty());

	const hlvm::FPrefabInstantiateResult Result =
		hlvm::InstantiatePrefab(World, UnknownComponent);
	HLVM_TEST_EXPECT_FALSE(Result.bSuccess);
	HLVM_TEST_EXPECT_EQ(World.GetEntityCount(), static_cast<TSIZE>(0));

	const hlvm::FPrefabDocument BadVector =
		hlvm::ParsePrefabText("entity Broken { transform position=(1, 2) }");
	HLVM_TEST_EXPECT_FALSE(BadVector.bSuccess);
	HLVM_TEST_EXPECT_TRUE(!BadVector.Error.empty());

	HLVM_LOG(LogTest, info, TXT("prefab malformed rejected: '{}'"), FString(UnknownComponent.Error));
}
