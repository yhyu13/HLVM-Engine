/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * Non-template implementation of FEcsWorld. Template component operations live
 * in EcsWorld.h because they depend on the caller's component type.
 */

#include "Ecs/EcsWorld.h"

#include <cstddef>
#include <string>
#include <utility>

namespace hlvm
{
	IEcsColumn::~IEcsColumn() = default;

	FEntity FEcsWorld::CreateEntity()
	{
		TUINT32 Index = 0;
		if (!FreeList.empty())
		{
			Index = FreeList.back();
			FreeList.pop_back();
		}
		else
		{
			Index = static_cast<TUINT32>(Slots.size());
			Slots.emplace_back();
		}

		FSlot& Slot = Slots[Index];
		Slot.bAlive = true;
		++AliveCount;

		const FEntity Entity(Index, Slot.Generation);

		const TUINT32 ArchetypeIndex = FindOrCreateArchetype(0);
		FEcsArchetype& Archetype = Archetypes[ArchetypeIndex];
		Archetype.Entities.push_back(Entity);

		Slot.Archetype = ArchetypeIndex;
		Slot.Row = static_cast<TUINT32>(Archetype.Entities.size() - 1);
		return Entity;
	}

	bool FEcsWorld::DestroyEntity(FEntity Entity)
	{
		if (!IsAlive(Entity))
		{
			return false;
		}

		FSlot& Slot = Slots[Entity.Index];
		const TUINT32 ArchetypeIndex = Slot.Archetype;
		const TSIZE Row = static_cast<TSIZE>(Slot.Row);

		RemoveRowFromArchetype(ArchetypeIndex, Row);

		Slot.bAlive = false;
		Slot.Generation += 1u;
		Slot.Archetype = 0;
		Slot.Row = 0;
		FreeList.push_back(Entity.Index);
		--AliveCount;
		return true;
	}

	bool FEcsWorld::IsAlive(FEntity Entity) const noexcept
	{
		const std::size_t Index = static_cast<std::size_t>(Entity.Index);
		return Index < Slots.size() && Slots[Index].bAlive && Slots[Index].Generation == Entity.Generation;
	}

	bool FEcsWorld::GetComponentIdByName(const char* Name, TUINT32& OutId) const
	{
		if (Name == nullptr || Name[0] == '\0')
		{
			return false;
		}
		const auto It = ComponentNameToId.find(std::string(Name));
		if (It == ComponentNameToId.end())
		{
			return false;
		}
		OutId = It->second;
		return true;
	}

	const char* FEcsWorld::GetComponentName(TUINT32 ComponentId) const noexcept
	{
		const std::size_t Index = static_cast<std::size_t>(ComponentId);
		if (Index >= ComponentNames.size() || ComponentNames[Index].empty())
		{
			return "";
		}
		return ComponentNames[Index].c_str();
	}

	TUINT32 FEcsWorld::FindOrCreateArchetype(TUINT64 Signature)
	{
		const auto Existing = ArchetypeBySignature.find(Signature);
		if (Existing != ArchetypeBySignature.end())
		{
			return Existing->second;
		}

		const TUINT32 NewIndex = static_cast<TUINT32>(Archetypes.size());
		FEcsArchetype Archetype;
		Archetype.Signature = Signature;

		for (TUINT32 ComponentId = 0; ComponentId < ecs_detail::kMaxComponentTypes; ++ComponentId)
		{
			const TUINT64 Bit = static_cast<TUINT64>(1) << ComponentId;
			if ((Signature & Bit) == 0)
			{
				continue;
			}
			HLVM_ENSURE(static_cast<std::size_t>(ComponentId) < ColumnFactories.size());
			HLVM_ENSURE(ColumnFactories[ComponentId] != nullptr);
			Archetype.Columns.emplace(ComponentId, ColumnFactories[ComponentId]());
		}

		Archetypes.push_back(std::move(Archetype));
		ArchetypeBySignature.emplace(Signature, NewIndex);
		return NewIndex;
	}

	void FEcsWorld::RemoveRowFromArchetype(TUINT32 ArchetypeIndex, TSIZE Row)
	{
		HLVM_ENSURE(static_cast<std::size_t>(ArchetypeIndex) < Archetypes.size());
		FEcsArchetype& Archetype = Archetypes[ArchetypeIndex];
		HLVM_ENSURE(!Archetype.Entities.empty());

		const std::size_t Index = static_cast<std::size_t>(Row);
		HLVM_ENSURE(Index < Archetype.Entities.size());

		for (auto& ColumnPair : Archetype.Columns)
		{
			ColumnPair.second->SwapRemove(Row);
		}

		const FEntity Moved = Archetype.Entities.back();
		Archetype.Entities[Index] = Moved;
		Archetype.Entities.pop_back();

		if (Moved.IsValid())
		{
			Slots[Moved.Index].Row = static_cast<TUINT32>(Index);
		}
	}

	void FEcsWorld::RegisterComponentName(TUINT32 ComponentId, const char* Name)
	{
		if (Name == nullptr || Name[0] == '\0')
		{
			return;
		}

		const std::size_t Index = static_cast<std::size_t>(ComponentId);
		if (ComponentNames.size() <= Index)
		{
			ComponentNames.resize(Index + 1);
		}
		ComponentNames[Index] = Name;
		ComponentNameToId[Name] = ComponentId;
	}
} // namespace hlvm
