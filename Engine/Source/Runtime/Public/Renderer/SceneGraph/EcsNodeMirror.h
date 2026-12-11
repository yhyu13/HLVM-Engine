/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FEcsNodeMirror - one-way ECS -> FNode transform mirror.
 *
 * Ownership split:
 *   - the ECS owns gameplay data (FEcsWorld, FTransformComponent);
 *   - FNode owns the render-side transform hierarchy.
 *
 * This class never writes back into the ECS. Sync() reads every entity that
 * has a FTransformComponent in stable handle order, creates or reuses one child
 * FNode per entity, copies position/rotation/scale, and then updates the world
 * transforms. Entities without a transform are not mirrored.
 *
 * No device is created here: FNode is a plain scene-graph object, so the
 * mirror is testable on a headless machine.
 */

#pragma once

#include <cstddef>
#include <memory>
#include <unordered_map>
#include <vector>

#include "Ecs/EcsComponents.h"
#include "Ecs/EcsTypes.h"
#include "Ecs/EcsWorld.h"
#include "Renderer/SceneGraph/FNode.h"

class FEcsNodeMirror
{
public:
	explicit FEcsNodeMirror(hlvm::FEcsWorld& InWorld);
	~FEcsNodeMirror() = default;

	FEcsNodeMirror(const FEcsNodeMirror&) = delete;
	FEcsNodeMirror& operator=(const FEcsNodeMirror&) = delete;
	FEcsNodeMirror(FEcsNodeMirror&&) = delete;
	FEcsNodeMirror& operator=(FEcsNodeMirror&&) = delete;

	// Read the world and update the FNode tree. Rebuilds the tree when the set
	// of mirrored entities changed; otherwise updates nodes in place, so a
	// node pointer stays valid across transform-only syncs.
	void Sync();

	HLVM_NODISCARD FNode* FindNode(hlvm::FEntity Entity);
	HLVM_NODISCARD const FNode* FindNode(hlvm::FEntity Entity) const;

	HLVM_NODISCARD TSIZE GetNodeCount() const noexcept;

	HLVM_NODISCARD FNode& GetRoot() noexcept
	{
		return *Root;
	}

	HLVM_NODISCARD const FNode& GetRoot() const noexcept
	{
		return *Root;
	}

private:
	struct FBinding
	{
		hlvm::FEntity Entity;
		FNode* Node = nullptr;
	};

	void Rebuild(const std::vector<hlvm::FEntity>& Entities);
	HLVM_NODISCARD FString MakeNodeName(hlvm::FEntity Entity) const;

	hlvm::FEcsWorld* World = nullptr;
	std::unique_ptr<FNode> Root;
	std::vector<FBinding> Bindings;
	std::unordered_map<TUINT32, std::size_t> EntityToBinding;
};

inline FEcsNodeMirror::FEcsNodeMirror(hlvm::FEcsWorld& InWorld)
	: World(&InWorld)
	, Root(std::make_unique<FNode>(FString(TXT("EcsRoot"))))
{
}

inline void FEcsNodeMirror::Sync()
{
	HLVM_ENSURE(World != nullptr);

	const std::vector<hlvm::FEntity> Entities = World->Query<hlvm::FTransformComponent>();

	bool bNeedsRebuild = Entities.size() != Bindings.size();
	if (!bNeedsRebuild)
	{
		for (std::size_t Index = 0; Index < Entities.size(); ++Index)
		{
			if (!(Bindings[Index].Entity == Entities[Index]))
			{
				bNeedsRebuild = true;
				break;
			}
		}
	}

	if (bNeedsRebuild)
	{
		Rebuild(Entities);
	}

	for (const hlvm::FEntity Entity : Entities)
	{
		FNode* Node = FindNode(Entity);
		HLVM_ENSURE(Node != nullptr);

		const hlvm::FTransformComponent* Transform = World->GetComponent<hlvm::FTransformComponent>(Entity);
		HLVM_ENSURE(Transform != nullptr);

		Node->SetPosition(FVec3(Transform->Position.X, Transform->Position.Y, Transform->Position.Z));
		Node->SetRotation(FVec3(Transform->Rotation.X, Transform->Rotation.Y, Transform->Rotation.Z));
		Node->SetScale(FVec3(Transform->Scale.X, Transform->Scale.Y, Transform->Scale.Z));
	}

	Root->UpdateWorldTransform();
}

inline FNode* FEcsNodeMirror::FindNode(hlvm::FEntity Entity)
{
	const auto It = EntityToBinding.find(Entity.Index);
	if (It == EntityToBinding.end())
	{
		return nullptr;
	}
	FBinding& Binding = Bindings[It->second];
	if (!(Binding.Entity == Entity))
	{
		return nullptr;
	}
	return Binding.Node;
}

inline const FNode* FEcsNodeMirror::FindNode(hlvm::FEntity Entity) const
{
	const auto It = EntityToBinding.find(Entity.Index);
	if (It == EntityToBinding.end())
	{
		return nullptr;
	}
	const FBinding& Binding = Bindings[It->second];
	if (!(Binding.Entity == Entity))
	{
		return nullptr;
	}
	return Binding.Node;
}

inline TSIZE FEcsNodeMirror::GetNodeCount() const noexcept
{
	return static_cast<TSIZE>(Bindings.size());
}

inline void FEcsNodeMirror::Rebuild(const std::vector<hlvm::FEntity>& Entities)
{
	Root = std::make_unique<FNode>(FString(TXT("EcsRoot")));
	Bindings.clear();
	EntityToBinding.clear();
	Bindings.reserve(Entities.size());

	for (const hlvm::FEntity Entity : Entities)
	{
		FNode& Node = Root->AddChild<FNode>(MakeNodeName(Entity));
		FBinding Binding;
		Binding.Entity = Entity;
		Binding.Node = &Node;
		EntityToBinding[Entity.Index] = Bindings.size();
		Bindings.push_back(Binding);
	}
}

inline FString FEcsNodeMirror::MakeNodeName(hlvm::FEntity Entity) const
{
	const hlvm::FNameComponent* Name = World->GetComponent<hlvm::FNameComponent>(Entity);
	if (Name != nullptr && !Name->Value.empty())
	{
		return FString(Name->Value);
	}
	return FString::Format(TXT("Entity_{}"), Entity.Index);
}
