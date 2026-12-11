/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FEcsWorld - minimal archetype ECS with generational handles and SoA columns.
 *
 * Storage model:
 *   - Entities are generational handles (FEntity). Slots are recycled but the
 *     generation increments, so an old handle never aliases the new occupant.
 *   - Entities are grouped into archetypes by a 64-bit component signature.
 *     Each archetype stores one contiguous column per component (SoA), so a
 *     query over an archetype walks a tight component array.
 *   - Adding/removing a component migrates the entity to the archetype with
 *     the new signature, copying existing columns and swap-removing the old
 *     row.
 *
 * Stable order contract:
 *   - Query<Ts...>() returns matching entities sorted by Index ascending,
 *     independent of archetype creation order or free-list history. Callers
 *     can iterate that result and get the same order on every run.
 *
 * Component types are identified by a per-type id assigned on first use. The
 * id only needs to be stable inside one process; prefab text maps stable names
 * to registered types. Up to 64 distinct component types are supported.
 *
 * No exceptions are used for control flow. HLVM_ENSURE guards internal
 * invariants; invalid handles return false/nullptr.
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Core/Assert.h"
#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"
#include "Ecs/EcsTypes.h"

namespace hlvm
{
	namespace ecs_detail
	{
		inline constexpr TUINT32 kMaxComponentTypes = 64;

		inline TUINT32 NextComponentTypeId() noexcept
		{
			static TUINT32 NextId = 0;
			return NextId++;
		}

		template <typename T>
		HLVM_NODISCARD TUINT32 ComponentTypeIdOf() noexcept
		{
			static const TUINT32 Id = NextComponentTypeId();
			return Id;
		}

		HLVM_NODISCARD inline TUINT64 SignatureBit(TUINT32 ComponentId)
		{
			HLVM_ENSURE(ComponentId < kMaxComponentTypes);
			return static_cast<TUINT64>(1) << ComponentId;
		}
	} // namespace ecs_detail

	// Type-erased column interface. One typed column exists per component type
	// in an archetype. The virtual destructor is defined in EcsWorld.cpp so the
	// class has a key function (avoids weak-vtable warnings).
	class IEcsColumn
	{
	public:
		IEcsColumn() = default;
		virtual ~IEcsColumn();
		IEcsColumn(const IEcsColumn&) = delete;
		IEcsColumn& operator=(const IEcsColumn&) = delete;

		HLVM_NODISCARD virtual TSIZE Size() const noexcept = 0;

		// Remove Row by moving the last element into its place. The caller is
		// responsible for keeping the matching entity array in sync.
		virtual void SwapRemove(TSIZE Row) = 0;

		// Append one element copied from Source at SourceRow. Source must be a
		// column of the same component type.
		virtual void AppendFrom(const IEcsColumn& Source, TSIZE SourceRow) = 0;
	};

	template <typename T>
	class TEcsColumn final : public IEcsColumn
	{
	public:
		using FValues = std::vector<T>;

		void Push(const T& Value)
		{
			Values.push_back(Value);
		}

		HLVM_NODISCARD TSIZE Size() const noexcept override
		{
			return static_cast<TSIZE>(Values.size());
		}

		void SwapRemove(TSIZE Row) override
		{
			const std::size_t Index = static_cast<std::size_t>(Row);
			HLVM_ENSURE(Index < Values.size());
			if (Index + 1 < Values.size())
			{
				Values[Index] = std::move(Values.back());
			}
			Values.pop_back();
		}

		void AppendFrom(const IEcsColumn& Source, TSIZE SourceRow) override
		{
			const auto& TypedSource = static_cast<const TEcsColumn&>(Source);
			const std::size_t Index = static_cast<std::size_t>(SourceRow);
			HLVM_ENSURE(Index < TypedSource.Values.size());
			Values.push_back(TypedSource.Values[Index]);
		}

		HLVM_NODISCARD const FValues& GetValues() const noexcept
		{
			return Values;
		}

		HLVM_NODISCARD FValues& GetValues() noexcept
		{
			return Values;
		}

	private:
		FValues Values;
	};

	// One signature group. Entities and every component column have the same
	// length and are indexed by the same row.
	struct FEcsArchetype
	{
		TUINT64 Signature = 0;
		std::vector<FEntity> Entities;
		std::unordered_map<TUINT32, std::unique_ptr<IEcsColumn>> Columns;
	};

	class FEcsWorld
	{
	public:
		FEcsWorld() = default;
		~FEcsWorld() = default;

		FEcsWorld(const FEcsWorld&) = delete;
		FEcsWorld& operator=(const FEcsWorld&) = delete;
		FEcsWorld(FEcsWorld&&) = delete;
		FEcsWorld& operator=(FEcsWorld&&) = delete;

		// --- Entity lifecycle ------------------------------------------------

		// Create an entity in the empty archetype. Reuses a freed slot when one
		// is available; the recycled handle gets the incremented generation.
		FEntity CreateEntity();

		// Destroy a live entity. Returns false for an invalid/stale handle.
		bool DestroyEntity(FEntity Entity);

		HLVM_NODISCARD bool IsAlive(FEntity Entity) const noexcept;

		// --- Component registration -----------------------------------------

		// Register a stable text name for a component type. Registration is
		// idempotent; the same name can be registered again with the same type.
		template <typename T>
		void RegisterComponent(const char* Name)
		{
			EnsureFactory<T>();
			RegisterComponentName(ecs_detail::ComponentTypeIdOf<T>(), Name);
		}

		HLVM_NODISCARD bool GetComponentIdByName(const char* Name, TUINT32& OutId) const;

		// Returns the registered name or an empty string for an unknown id.
		HLVM_NODISCARD const char* GetComponentName(TUINT32 ComponentId) const noexcept;

		// --- Component access ------------------------------------------------

		// Add or overwrite a component. Returns false for an invalid handle.
		template <typename T>
		bool AddComponent(FEntity Entity, const T& Value);

		// Remove a component. Returns false if the entity is invalid or does not
		// have the component.
		template <typename T>
		bool RemoveComponent(FEntity Entity);

		template <typename T>
		HLVM_NODISCARD bool HasComponent(FEntity Entity) const;

		template <typename T>
		HLVM_NODISCARD T* GetComponent(FEntity Entity);

		template <typename T>
		HLVM_NODISCARD const T* GetComponent(FEntity Entity) const;

		// Exposes the contiguous SoA column that stores this entity's component.
		// Returns nullptr if the entity lacks the component. Used by tests and
		// by systems that want to walk a column in bulk.
		template <typename T>
		HLVM_NODISCARD const std::vector<T>* GetColumnValues(FEntity Entity) const;

		// --- Queries ---------------------------------------------------------

		// Entities that have every requested component, sorted by Index.
		template <typename... Ts>
		HLVM_NODISCARD std::vector<FEntity> Query() const;

		// Visit matching entities in the same stable order as Query(). The
		// callback receives (FEntity, Ts&...).
		template <typename... Ts, typename Fn>
		void ForEach(Fn&& Function);

		// Const overload; the callback receives const component references.
		template <typename... Ts, typename Fn>
		void ForEach(Fn&& Function) const;

		template <typename T>
		HLVM_NODISCARD TSIZE CountWith() const;

		// --- Introspection ---------------------------------------------------

		HLVM_NODISCARD TSIZE GetEntityCount() const noexcept
		{
			return AliveCount;
		}

		HLVM_NODISCARD TSIZE GetArchetypeCount() const noexcept
		{
			return static_cast<TSIZE>(Archetypes.size());
		}

	private:
		struct FSlot
		{
			TUINT32 Generation = 0;
			bool bAlive = false;
			TUINT32 Archetype = 0;
			TUINT32 Row = 0;
		};

		using FColumnFactory = std::unique_ptr<IEcsColumn> (*)();

		template <typename T>
		static std::unique_ptr<IEcsColumn> MakeColumn()
		{
			return std::make_unique<TEcsColumn<T>>();
		}

		template <typename T>
		void EnsureFactory()
		{
			const TUINT32 ComponentId = ecs_detail::ComponentTypeIdOf<T>();
			HLVM_ENSURE(ComponentId < ecs_detail::kMaxComponentTypes);
			if (ColumnFactories.size() <= static_cast<std::size_t>(ComponentId))
			{
				ColumnFactories.resize(static_cast<std::size_t>(ComponentId) + 1);
			}
			if (!ColumnFactories[ComponentId])
			{
				ColumnFactories[ComponentId] = &FEcsWorld::MakeColumn<T>;
			}
		}

		HLVM_NODISCARD TUINT32 FindOrCreateArchetype(TUINT64 Signature);
		void RemoveRowFromArchetype(TUINT32 ArchetypeIndex, TSIZE Row);
		void RegisterComponentName(TUINT32 ComponentId, const char* Name);

		std::vector<FSlot> Slots;
		std::vector<TUINT32> FreeList;
		std::vector<FEcsArchetype> Archetypes;
		std::unordered_map<TUINT64, TUINT32> ArchetypeBySignature;
		std::vector<FColumnFactory> ColumnFactories;
		std::vector<std::string> ComponentNames;
		std::unordered_map<std::string, TUINT32> ComponentNameToId;
		TSIZE AliveCount = 0;
	};

	// -------------------------------------------------------------------------
	// Template implementations
	// -------------------------------------------------------------------------

	template <typename T>
	bool FEcsWorld::AddComponent(FEntity Entity, const T& Value)
	{
		EnsureFactory<T>();
		if (!IsAlive(Entity))
		{
			return false;
		}

		const TUINT32 ComponentId = ecs_detail::ComponentTypeIdOf<T>();
		const TUINT64 Bit = ecs_detail::SignatureBit(ComponentId);
		const TUINT32 SourceArchetypeIndex = Slots[Entity.Index].Archetype;
		const TUINT64 SourceSignature = Archetypes[SourceArchetypeIndex].Signature;

		if ((SourceSignature & Bit) != 0)
		{
			T* Existing = GetComponent<T>(Entity);
			HLVM_ENSURE(Existing != nullptr);
			*Existing = Value;
			return true;
		}

		const TSIZE SourceRow = static_cast<TSIZE>(Slots[Entity.Index].Row);
		const TUINT32 DestArchetypeIndex = FindOrCreateArchetype(SourceSignature | Bit);

		// Re-fetch after FindOrCreateArchetype: the archetype vector may have
		// reallocated.
		FEcsArchetype& Source = Archetypes[SourceArchetypeIndex];
		FEcsArchetype& Dest = Archetypes[DestArchetypeIndex];

		Dest.Entities.push_back(Entity);
		const TSIZE DestRow = static_cast<TSIZE>(Dest.Entities.size() - 1);

		for (auto& ColumnPair : Source.Columns)
		{
			const auto DestIt = Dest.Columns.find(ColumnPair.first);
			HLVM_ENSURE(DestIt != Dest.Columns.end());
			DestIt->second->AppendFrom(*ColumnPair.second, SourceRow);
		}

		const auto NewColumnIt = Dest.Columns.find(ComponentId);
		HLVM_ENSURE(NewColumnIt != Dest.Columns.end());
		auto& NewColumn = static_cast<TEcsColumn<T>&>(*NewColumnIt->second);
		NewColumn.Push(Value);

		RemoveRowFromArchetype(SourceArchetypeIndex, SourceRow);
		Slots[Entity.Index].Archetype = DestArchetypeIndex;
		Slots[Entity.Index].Row = static_cast<TUINT32>(DestRow);
		return true;
	}

	template <typename T>
	bool FEcsWorld::RemoveComponent(FEntity Entity)
	{
		if (!IsAlive(Entity))
		{
			return false;
		}

		const TUINT32 ComponentId = ecs_detail::ComponentTypeIdOf<T>();
		const TUINT64 Bit = ecs_detail::SignatureBit(ComponentId);
		const TUINT32 SourceArchetypeIndex = Slots[Entity.Index].Archetype;
		const TUINT64 SourceSignature = Archetypes[SourceArchetypeIndex].Signature;

		if ((SourceSignature & Bit) == 0)
		{
			return false;
		}

		const TSIZE SourceRow = static_cast<TSIZE>(Slots[Entity.Index].Row);
		const TUINT32 DestArchetypeIndex = FindOrCreateArchetype(SourceSignature & ~Bit);

		FEcsArchetype& Source = Archetypes[SourceArchetypeIndex];
		FEcsArchetype& Dest = Archetypes[DestArchetypeIndex];

		Dest.Entities.push_back(Entity);
		const TSIZE DestRow = static_cast<TSIZE>(Dest.Entities.size() - 1);

		for (auto& ColumnPair : Source.Columns)
		{
			if (ColumnPair.first == ComponentId)
			{
				continue;
			}
			const auto DestIt = Dest.Columns.find(ColumnPair.first);
			HLVM_ENSURE(DestIt != Dest.Columns.end());
			DestIt->second->AppendFrom(*ColumnPair.second, SourceRow);
		}

		RemoveRowFromArchetype(SourceArchetypeIndex, SourceRow);
		Slots[Entity.Index].Archetype = DestArchetypeIndex;
		Slots[Entity.Index].Row = static_cast<TUINT32>(DestRow);
		return true;
	}

	template <typename T>
	bool FEcsWorld::HasComponent(FEntity Entity) const
	{
		if (!IsAlive(Entity))
		{
			return false;
		}
		const FEcsArchetype& Archetype = Archetypes[Slots[Entity.Index].Archetype];
		return Archetype.Columns.find(ecs_detail::ComponentTypeIdOf<T>()) != Archetype.Columns.end();
	}

	template <typename T>
	T* FEcsWorld::GetComponent(FEntity Entity)
	{
		if (!IsAlive(Entity))
		{
			return nullptr;
		}
		const FSlot& Slot = Slots[Entity.Index];
		FEcsArchetype& Archetype = Archetypes[Slot.Archetype];
		const auto It = Archetype.Columns.find(ecs_detail::ComponentTypeIdOf<T>());
		if (It == Archetype.Columns.end())
		{
			return nullptr;
		}
		auto& Column = static_cast<TEcsColumn<T>&>(*It->second);
		const std::size_t Row = static_cast<std::size_t>(Slot.Row);
		HLVM_ENSURE(Row < Column.GetValues().size());
		return &Column.GetValues()[Row];
	}

	template <typename T>
	const T* FEcsWorld::GetComponent(FEntity Entity) const
	{
		if (!IsAlive(Entity))
		{
			return nullptr;
		}
		const FSlot& Slot = Slots[Entity.Index];
		const FEcsArchetype& Archetype = Archetypes[Slot.Archetype];
		const auto It = Archetype.Columns.find(ecs_detail::ComponentTypeIdOf<T>());
		if (It == Archetype.Columns.end())
		{
			return nullptr;
		}
		const auto& Column = static_cast<const TEcsColumn<T>&>(*It->second);
		const std::size_t Row = static_cast<std::size_t>(Slot.Row);
		HLVM_ENSURE(Row < Column.GetValues().size());
		return &Column.GetValues()[Row];
	}

	template <typename T>
	const std::vector<T>* FEcsWorld::GetColumnValues(FEntity Entity) const
	{
		if (!IsAlive(Entity))
		{
			return nullptr;
		}
		const FSlot& Slot = Slots[Entity.Index];
		const FEcsArchetype& Archetype = Archetypes[Slot.Archetype];
		const auto It = Archetype.Columns.find(ecs_detail::ComponentTypeIdOf<T>());
		if (It == Archetype.Columns.end())
		{
			return nullptr;
		}
		const auto& Column = static_cast<const TEcsColumn<T>&>(*It->second);
		return &Column.GetValues();
	}

	template <typename... Ts>
	std::vector<FEntity> FEcsWorld::Query() const
	{
		TUINT64 Mask = 0;
		((Mask |= ecs_detail::SignatureBit(ecs_detail::ComponentTypeIdOf<Ts>())), ...);

		std::vector<FEntity> Result;
		for (const FEcsArchetype& Archetype : Archetypes)
		{
			if ((Archetype.Signature & Mask) == Mask)
			{
				Result.insert(Result.end(), Archetype.Entities.begin(), Archetype.Entities.end());
			}
		}

		std::sort(Result.begin(), Result.end(), [](const FEntity& Left, const FEntity& Right) {
			return Left.Index < Right.Index;
		});
		return Result;
	}

	template <typename... Ts, typename Fn>
	void FEcsWorld::ForEach(Fn&& Function)
	{
		const std::vector<FEntity> Entities = Query<Ts...>();
		for (const FEntity Entity : Entities)
		{
			Function(Entity, *GetComponent<Ts>(Entity)...);
		}
	}

	template <typename... Ts, typename Fn>
	void FEcsWorld::ForEach(Fn&& Function) const
	{
		const std::vector<FEntity> Entities = Query<Ts...>();
		for (const FEntity Entity : Entities)
		{
			Function(Entity, *GetComponent<Ts>(Entity)...);
		}
	}

	template <typename T>
	TSIZE FEcsWorld::CountWith() const
	{
		const TUINT64 Bit = ecs_detail::SignatureBit(ecs_detail::ComponentTypeIdOf<T>());
		TSIZE Count = 0;
		for (const FEcsArchetype& Archetype : Archetypes)
		{
			if ((Archetype.Signature & Bit) != 0)
			{
				Count += static_cast<TSIZE>(Archetype.Entities.size());
			}
		}
		return Count;
	}
} // namespace hlvm
