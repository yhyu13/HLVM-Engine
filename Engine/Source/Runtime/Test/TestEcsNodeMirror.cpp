/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestEcsNodeMirror - L2 behaviour tests for the one-way ECS -> FNode mirror.
 *
 * Deliberately headless: FNode is constructed directly and no NVRHI device or
 * Vulkan instance is created. This proves the mirror logic on a machine with
 * no GPU.
 *
 * Covered properties:
 *   - every entity with a transform gets one FNode child with its authored name;
 *   - component changes flow into the node's local and world transform on the
 *     next Sync, without recreating the node.
 */

#include "Test.h"

#include "Ecs/EcsComponents.h"
#include "Ecs/EcsWorld.h"
#include "Ecs/Prefab.h"
#include "Renderer/SceneGraph/EcsNodeMirror.h"

#include <cstddef>
#include <string>
#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

namespace
{
	const char* MirrorPrefabText()
	{
		return R"prefab(
entity Player {
    transform position=(1, 2, 3) rotation=(0, 0, 0) scale=(1, 1, 1)
}
entity Enemy {
    transform position=(5, 0, 0)
}
)prefab";
	}
} // namespace

RECORD(test_ecs_node_mirror_sync, true)
{
	hlvm::FEcsWorld World;
	const hlvm::FPrefabInstantiateResult Result = hlvm::InstantiatePrefabText(World, MirrorPrefabText());
	HLVM_TEST_EXPECT_TRUE(Result.bSuccess);
	HLVM_TEST_EXPECT_EQ(Result.GetEntityCount(), static_cast<TSIZE>(2));

	FEcsNodeMirror Mirror(World);
	Mirror.Sync();

	HLVM_TEST_EXPECT_EQ(Mirror.GetNodeCount(), static_cast<TSIZE>(2));
	HLVM_TEST_EXPECT_EQ(Mirror.GetRoot().NumChildren(), static_cast<TSIZE>(2));
	HLVM_TEST_EXPECT_EQ(Mirror.GetRoot().GetChildren()[0]->GetName(), FString(TXT("Player")));
	HLVM_TEST_EXPECT_EQ(Mirror.GetRoot().GetChildren()[1]->GetName(), FString(TXT("Enemy")));

	for (const hlvm::FPrefabEntityRecord& Record : Result.Entities)
	{
		FNode* Node = Mirror.FindNode(Record.Entity);
		HLVM_TEST_EXPECT_NE(Node, nullptr);
		const hlvm::FTransformComponent* Transform = World.GetComponent<hlvm::FTransformComponent>(Record.Entity);
		HLVM_TEST_EXPECT_NE(Transform, nullptr);
		if (Node != nullptr && Transform != nullptr)
		{
			HLVM_TEST_EXPECT_EQ(Node->GetName(), FString(Record.Name));
			HLVM_TEST_EXPECT_EQ(Node->GetPosition(),
				FVec3(Transform->Position.X, Transform->Position.Y, Transform->Position.Z));
		}
	}

	HLVM_LOG(LogTest, info, TXT("ecs mirror: {} nodes mirrored, root children={}"),
		static_cast<TUINT64>(Mirror.GetNodeCount()),
		Mirror.GetRoot().NumChildren());
}

RECORD(test_ecs_node_mirror_transform_update, true)
{
	hlvm::FEcsWorld World;
	const hlvm::FPrefabInstantiateResult Result = hlvm::InstantiatePrefabText(World, MirrorPrefabText());
	HLVM_TEST_EXPECT_TRUE(Result.bSuccess);

	FEcsNodeMirror Mirror(World);
	Mirror.Sync();

	const hlvm::FEntity Entity = Result.Entities[0].Entity;
	FNode* NodeBefore = Mirror.FindNode(Entity);
	HLVM_TEST_EXPECT_NE(NodeBefore, nullptr);

	hlvm::FTransformComponent* Transform = World.GetComponent<hlvm::FTransformComponent>(Entity);
	HLVM_TEST_EXPECT_NE(Transform, nullptr);
	if (Transform != nullptr)
	{
		Transform->Position = hlvm::FEcsVec3(9.0F, 8.0F, 7.0F);
	}

	Mirror.Sync();

	FNode* NodeAfter = Mirror.FindNode(Entity);
	HLVM_TEST_EXPECT_NE(NodeAfter, nullptr);
	// Transform-only sync must reuse the node, not rebuild the tree.
	HLVM_TEST_EXPECT_EQ(NodeAfter, NodeBefore);

	if (NodeAfter != nullptr)
	{
		HLVM_TEST_EXPECT_EQ(NodeAfter->GetPosition(), FVec3(9.0F, 8.0F, 7.0F));
		const FNode::FDecomposedTransform Decomposed = NodeAfter->GetDecomposedTransform();
		HLVM_TEST_EXPECT_EQ(Decomposed.Translation, FVec3(9.0F, 8.0F, 7.0F));
		HLVM_LOG(LogTest, info, TXT("ecs mirror: FNode '{}' world transform updated to ({}, {}, {})"),
			NodeAfter->GetName(),
			Decomposed.Translation.x,
			Decomposed.Translation.y,
			Decomposed.Translation.z);
	}
}
