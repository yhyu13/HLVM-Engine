/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestSnapshotDiff — L2 behaviour tests for the JSON snapshot diff.
 *
 * Core property: two snapshots that differ in exactly one field produce exactly
 * one diff entry naming that entity and field. The derived tick hash must not
 * appear as a second change.
 */

#include "Test.h"

#include "World/SnapshotDiff.h"
#include "World/WorldSnapshot.h"

#include <rapidjson/document.h>

#include <string>
#include <utility>

DECLARE_LOG_CATEGORY(LogTest)

using namespace hlvm;

namespace
{
	FWorldSnapshot MakeBaseSnapshot()
	{
		FWorldSnapshot Snapshot;
		Snapshot.TickIndex = 10;
		Snapshot.RootSeed = 1234;
		Snapshot.Camera.Location = FWorldVec3{ 0.0F, 2.0F, 8.0F };
		Snapshot.Camera.Target = FWorldVec3{ 0.0F, 0.0F, 0.0F };
		Snapshot.Camera.FieldOfViewDegrees = 60.0F;

		FWorldEntity Player;
		Player.Id = 7;
		Player.Name = TXT("Player");
		Player.Transform.Location = FWorldVec3{ 1.0F, 0.0F, 2.0F };
		Player.Transform.Rotation = FWorldVec3{ 0.0F, 0.0F, 0.0F };
		Player.Transform.Scale = FWorldVec3{ 1.0F, 1.0F, 1.0F };

		FWorldComponent Health;
		Health.Type = TXT("Health");
		Health.Fields.push_back(
			FWorldComponentField{ TXT("value"), FWorldComponentValue::MakeInt(100) });
		Player.Components.push_back(Health);

		FWorldEntity Door;
		Door.Id = 12;
		Door.Name = TXT("Door");
		Door.Transform.Location = FWorldVec3{ 5.0F, 0.0F, 0.0F };

		Snapshot.Entities.push_back(Player);
		Snapshot.Entities.push_back(Door);

		FWorldRngStreamState Stream;
		Stream.Name = TXT("gameplay");
		Stream.Seed = 99;
		Stream.State = 123456;
		Snapshot.RngStreams.push_back(Stream);

		Snapshot.PendingLoads.push_back(
			FWorldPendingLoad{ TXT("Textures/Wall.dds"), TXT("pending") });

		hlvm::FWorldSnapshotIO::RefreshDerivedHash(Snapshot);
		return Snapshot;
	}

	FWorldComponentField* FindField(FWorldEntity& Entity, const char* Type, const char* FieldName)
	{
		for (FWorldComponent& Component : Entity.Components)
		{
			if (Component.Type != FString(Type))
			{
				continue;
			}
			for (FWorldComponentField& Field : Component.Fields)
			{
				if (Field.Name == FString(FieldName))
				{
					return &Field;
				}
			}
		}
		return nullptr;
	}
} // namespace

RECORD(test_snapshot_diff_single_transform_field, true)
{
	FWorldSnapshot Base = MakeBaseSnapshot();
	FWorldSnapshot Changed = Base;

	FWorldEntity* Player = hlvm::FWorldSnapshotIO::FindEntity(Changed, 7);
	HLVM_TEST_EXPECT_TRUE(Player != nullptr);
	if (Player == nullptr)
	{
		return;
	}
	Player->Transform.Location.X = 4.5F;
	hlvm::FWorldSnapshotIO::RefreshDerivedHash(Changed);

	// The derived hash changed, but the diff must ignore it.
	HLVM_TEST_EXPECT_NE(Base.TickHash, Changed.TickHash);

	const hlvm::FSnapshotDiff Diff = hlvm::FSnapshotDiffer::Diff(Base, Changed);
	HLVM_TEST_EXPECT_EQ(Diff.Entries.size(), static_cast<size_t>(1));

	if (Diff.Entries.size() == 1)
	{
		const hlvm::FSnapshotDiffEntry& Entry = Diff.Entries[0];
		HLVM_TEST_EXPECT_EQ(Entry.Kind, hlvm::ESnapshotDiffKind::Changed);
		HLVM_TEST_EXPECT_EQ(Entry.Path, FString(TXT("entities/7/transform/location/x")));
		HLVM_TEST_EXPECT_TRUE(Entry.bEntityScoped);
		HLVM_TEST_EXPECT_EQ(Entry.EntityId, static_cast<TUINT32>(7));
		HLVM_TEST_EXPECT_EQ(Entry.Field, FString(TXT("transform.location.x")));
		HLVM_TEST_EXPECT_TRUE(Entry.bHasOld);
		HLVM_TEST_EXPECT_TRUE(Entry.bHasNew);
		HLVM_TEST_EXPECT_EQ(Entry.OldValue.Type, hlvm::EWorldComponentValueType::Float);
		HLVM_TEST_EXPECT_EQ(Entry.NewValue.Type, hlvm::EWorldComponentValueType::Float);
		HLVM_TEST_EXPECT_EQ(Entry.OldValue.FloatValue, 1.0F);
		HLVM_TEST_EXPECT_EQ(Entry.NewValue.FloatValue, 4.5F);
	}

	FString Json;
	HLVM_TEST_EXPECT_TRUE(hlvm::FSnapshotDiffer::ToJson(Diff, Json));

	rapidjson::Document Document;
	Document.Parse(Json.ToCharCStr(), Json.size());
	HLVM_TEST_EXPECT_FALSE(Document.HasParseError());
	HLVM_TEST_EXPECT_TRUE(Document.IsObject());
	HLVM_TEST_EXPECT_EQ(Document["change_count"].GetUint(), 1u);

	const rapidjson::Value& Changes = Document["changes"];
	HLVM_TEST_EXPECT_TRUE(Changes.IsArray());
	HLVM_TEST_EXPECT_EQ(Changes.Size(), 1u);
	if (Changes.IsArray() && Changes.Size() == 1)
	{
		HLVM_TEST_EXPECT_EQ(FString(Changes[0]["path"].GetString()),
			FString(TXT("entities/7/transform/location/x")));
	}

	HLVM_LOG(LogTest, info,
		TXT("snapshot-diff changes={} path={} field={}"), static_cast<TUINT64>(Diff.Entries.size()),
		Diff.Entries[0].Path, Diff.Entries[0].Field);
}

RECORD(test_snapshot_diff_identical_is_empty, true)
{
	const FWorldSnapshot Base = MakeBaseSnapshot();
	const hlvm::FSnapshotDiff Diff = hlvm::FSnapshotDiffer::Diff(Base, Base);

	HLVM_TEST_EXPECT_TRUE(Diff.IsEmpty());

	FString Json;
	HLVM_TEST_EXPECT_TRUE(hlvm::FSnapshotDiffer::ToJson(Diff, Json));
	rapidjson::Document Document;
	Document.Parse(Json.ToCharCStr(), Json.size());
	HLVM_TEST_EXPECT_FALSE(Document.HasParseError());
	HLVM_TEST_EXPECT_EQ(Document["change_count"].GetUint(), 0u);
}

RECORD(test_snapshot_diff_single_component_field, true)
{
	FWorldSnapshot Base = MakeBaseSnapshot();
	FWorldSnapshot Changed = Base;

	FWorldEntity* Player = hlvm::FWorldSnapshotIO::FindEntity(Changed, 7);
	HLVM_TEST_EXPECT_TRUE(Player != nullptr);
	if (Player == nullptr)
	{
		return;
	}

	FWorldComponentField* Field = FindField(*Player, "Health", "value");
	HLVM_TEST_EXPECT_TRUE(Field != nullptr);
	if (Field == nullptr)
	{
		return;
	}

	Field->Value = FWorldComponentValue::MakeInt(75);
	hlvm::FWorldSnapshotIO::RefreshDerivedHash(Changed);

	const hlvm::FSnapshotDiff Diff = hlvm::FSnapshotDiffer::Diff(Base, Changed);
	HLVM_TEST_EXPECT_EQ(Diff.Entries.size(), static_cast<size_t>(1));

	if (Diff.Entries.size() == 1)
	{
		const hlvm::FSnapshotDiffEntry& Entry = Diff.Entries[0];
		HLVM_TEST_EXPECT_EQ(Entry.Kind, hlvm::ESnapshotDiffKind::Changed);
		HLVM_TEST_EXPECT_EQ(Entry.Path, FString(TXT("entities/7/components/Health/value")));
		HLVM_TEST_EXPECT_EQ(Entry.Field, FString(TXT("components.Health.value")));
		HLVM_TEST_EXPECT_EQ(Entry.OldValue.IntValue, static_cast<TINT64>(100));
		HLVM_TEST_EXPECT_EQ(Entry.NewValue.IntValue, static_cast<TINT64>(75));
	}
}

RECORD(test_snapshot_diff_ignores_array_order, true)
{
	FWorldSnapshot Base = MakeBaseSnapshot();
	FWorldSnapshot Reordered = Base;

	// Reordering entities must not produce a diff entry.
	std::swap(Reordered.Entities[0], Reordered.Entities[1]);
	hlvm::FWorldSnapshotIO::RefreshDerivedHash(Reordered);

	const hlvm::FSnapshotDiff Diff = hlvm::FSnapshotDiffer::Diff(Base, Reordered);
	HLVM_TEST_EXPECT_TRUE(Diff.IsEmpty());
}
