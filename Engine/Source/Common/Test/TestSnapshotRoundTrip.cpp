/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestSnapshotRoundTrip — L2 behaviour tests for FWorldSnapshot save/load.
 *
 * Proves that a snapshot of entities, transforms, typed components, RNG stream
 * positions, and pending async loads survives a JSON round trip and produces
 * the identical per-tick hash. It also proves that a restored RNG stream
 * resumes the same draw sequence.
 */

#include "Test.h"

#include "Determinism/RngStreamGraph.h"
#include "World/WorldSnapshot.h"

#include <filesystem>
#include <string>

DECLARE_LOG_CATEGORY(LogTest)

using namespace hlvm;

namespace
{
	const FWorldComponentField* FindField(const FWorldComponent& Component, const char* Name)
	{
		for (const FWorldComponentField& Field : Component.Fields)
		{
			if (Field.Name == FString(Name))
			{
				return &Field;
			}
		}
		return nullptr;
	}

	const FWorldComponent* FindComponent(const FWorldEntity& Entity, const char* Type)
	{
		for (const FWorldComponent& Component : Entity.Components)
		{
			if (Component.Type == FString(Type))
			{
				return &Component;
			}
		}
		return nullptr;
	}

	const FWorldRngStreamState* FindStream(const FWorldSnapshot& Snapshot, const char* Name)
	{
		for (const FWorldRngStreamState& Stream : Snapshot.RngStreams)
		{
			if (Stream.Name == FString(Name))
			{
				return &Stream;
			}
		}
		return nullptr;
	}

	void BuildWorld(FWorldSnapshot& Snapshot, hlvm::FRngStreamGraph& Graph, TUINT32& OutGameplayStream)
	{
		Snapshot.TickIndex = 42;
		Snapshot.RootSeed = 0xDEADBEEFu;
		Snapshot.Camera.Location = FWorldVec3{ 2.0F, 3.0F, 4.0F };
		Snapshot.Camera.Target = FWorldVec3{ 0.0F, 0.0F, -10.0F };
		Snapshot.Camera.FieldOfViewDegrees = 65.0F;

		FWorldEntity Player;
		Player.Id = 7;
		Player.Name = TXT("Player");
		Player.Transform.Location = FWorldVec3{ 1.5F, 0.0F, 2.25F };
		Player.Transform.Rotation = FWorldVec3{ 0.0F, 90.0F, 0.0F };
		Player.Transform.Scale = FWorldVec3{ 1.0F, 2.0F, 1.0F };

		FWorldComponent Health;
		Health.Type = TXT("Health");
		Health.Fields.push_back(
			FWorldComponentField{ TXT("value"), FWorldComponentValue::MakeInt(100) });
		Health.Fields.push_back(
			FWorldComponentField{ TXT("alive"), FWorldComponentValue::MakeBool(true) });
		Player.Components.push_back(Health);

		FWorldComponent Velocity;
		Velocity.Type = TXT("Velocity");
		Velocity.Fields.push_back(FWorldComponentField{ TXT("linear"),
			FWorldComponentValue::MakeVec3(FWorldVec3{ 0.5F, 0.0F, -1.0F }) });
		Player.Components.push_back(Velocity);

		FWorldEntity Crate;
		Crate.Id = 9;
		Crate.Name = TXT("Crate");
		Crate.Transform.Location = FWorldVec3{ -4.0F, 1.0F, 8.0F };
		Crate.Transform.Scale = FWorldVec3{ 0.5F, 0.5F, 0.5F };

		FWorldComponent Tag;
		Tag.Type = TXT("Tag");
		Tag.Fields.push_back(
			FWorldComponentField{ TXT("name"), FWorldComponentValue::MakeString(TXT("loot")) });
		Crate.Components.push_back(Tag);

		FWorldEntity Light;
		Light.Id = 42;
		Light.Name = TXT("KeyLight");
		Light.Transform.Location = FWorldVec3{ 10.0F, 12.0F, 6.0F };
		Light.Transform.Rotation = FWorldVec3{ -45.0F, 30.0F, 0.0F };

		FWorldComponent Intensity;
		Intensity.Type = TXT("Light");
		Intensity.Fields.push_back(
			FWorldComponentField{ TXT("intensity"), FWorldComponentValue::MakeFloat(3.75F) });
		Light.Components.push_back(Intensity);

		Snapshot.Entities.push_back(Player);
		Snapshot.Entities.push_back(Crate);
		Snapshot.Entities.push_back(Light);

		Graph.Reset(Snapshot.RootSeed);
		OutGameplayStream = Graph.CreateStream("gameplay");
		const TUINT32 SpawnStream = Graph.CreateStream("spawn");
		for (int Index = 0; Index < 5; ++Index)
		{
			(void)Graph.NextUInt64(OutGameplayStream);
		}
		(void)Graph.NextFloat01(SpawnStream);

		FWorldRngStreamState GameplayState;
		GameplayState.Name = TXT("gameplay");
		GameplayState.Seed = Graph.GetStreamSeed(OutGameplayStream);
		GameplayState.State = Graph.GetStreamState(OutGameplayStream);
		Snapshot.RngStreams.push_back(GameplayState);

		FWorldRngStreamState SpawnState;
		SpawnState.Name = TXT("spawn");
		SpawnState.Seed = Graph.GetStreamSeed(SpawnStream);
		SpawnState.State = Graph.GetStreamState(SpawnStream);
		Snapshot.RngStreams.push_back(SpawnState);

		Snapshot.PendingLoads.push_back(
			FWorldPendingLoad{ TXT("Textures/Rock_A.dds"), TXT("in_flight") });
		Snapshot.PendingLoads.push_back(
			FWorldPendingLoad{ TXT("Meshes/Tree_B.mesh"), TXT("pending") });

		hlvm::FWorldSnapshotIO::RefreshDerivedHash(Snapshot);
	}
} // namespace

RECORD(test_snapshot_roundtrip_restores_state_and_hash, true)
{
	FWorldSnapshot Original;
	hlvm::FRngStreamGraph Graph;
	TUINT32 GameplayStream = 0;
	BuildWorld(Original, Graph, GameplayStream);

	HLVM_TEST_EXPECT_NE(Original.TickHash, static_cast<TUINT64>(0));

	const std::filesystem::path TempPath =
		std::filesystem::temp_directory_path() / "hlvm_s3_snapshot_roundtrip.json";
	const FString TempPathString(TempPath.string());

	HLVM_TEST_EXPECT_TRUE(hlvm::FWorldSnapshotIO::Save(Original, TempPathString));

	FWorldSnapshot Loaded;
	HLVM_TEST_EXPECT_TRUE(hlvm::FWorldSnapshotIO::Load(Loaded, TempPathString));
	std::filesystem::remove(TempPath);

	HLVM_TEST_EXPECT_EQ(Loaded.TickIndex, Original.TickIndex);
	HLVM_TEST_EXPECT_EQ(Loaded.RootSeed, Original.RootSeed);
	HLVM_TEST_EXPECT_EQ(Loaded.Camera.Location, Original.Camera.Location);
	HLVM_TEST_EXPECT_EQ(Loaded.Camera.Target, Original.Camera.Target);
	HLVM_TEST_EXPECT_EQ(Loaded.Camera.FieldOfViewDegrees, Original.Camera.FieldOfViewDegrees);

	HLVM_TEST_EXPECT_EQ(Loaded.Entities.size(), Original.Entities.size());
	HLVM_TEST_EXPECT_EQ(Loaded.RngStreams.size(), Original.RngStreams.size());
	HLVM_TEST_EXPECT_EQ(Loaded.PendingLoads.size(), Original.PendingLoads.size());

	const FWorldEntity* LoadedPlayer = hlvm::FWorldSnapshotIO::FindEntity(Loaded, 7);
	HLVM_TEST_EXPECT_TRUE(LoadedPlayer != nullptr);
	if (LoadedPlayer != nullptr)
	{
		HLVM_TEST_EXPECT_EQ(LoadedPlayer->Name, FString(TXT("Player")));
		HLVM_TEST_EXPECT_EQ(LoadedPlayer->Transform, Original.Entities[0].Transform);
		HLVM_TEST_EXPECT_EQ(LoadedPlayer->Components.size(), static_cast<size_t>(2));

		const FWorldComponent* Health = FindComponent(*LoadedPlayer, "Health");
		HLVM_TEST_EXPECT_TRUE(Health != nullptr);
		if (Health != nullptr)
		{
			const FWorldComponentField* Value = FindField(*Health, "value");
			HLVM_TEST_EXPECT_TRUE(Value != nullptr);
			if (Value != nullptr)
			{
				HLVM_TEST_EXPECT_EQ(Value->Value.Type, hlvm::EWorldComponentValueType::Int);
				HLVM_TEST_EXPECT_EQ(Value->Value.IntValue, static_cast<TINT64>(100));
			}

			const FWorldComponentField* Alive = FindField(*Health, "alive");
			HLVM_TEST_EXPECT_TRUE(Alive != nullptr);
			if (Alive != nullptr)
			{
				HLVM_TEST_EXPECT_EQ(Alive->Value.Type, hlvm::EWorldComponentValueType::Bool);
				HLVM_TEST_EXPECT_TRUE(Alive->Value.BoolValue);
			}
		}

		const FWorldComponent* Velocity = FindComponent(*LoadedPlayer, "Velocity");
		HLVM_TEST_EXPECT_TRUE(Velocity != nullptr);
		if (Velocity != nullptr)
		{
			const FWorldComponentField* Linear = FindField(*Velocity, "linear");
			HLVM_TEST_EXPECT_TRUE(Linear != nullptr);
			if (Linear != nullptr)
			{
				HLVM_TEST_EXPECT_EQ(Linear->Value.Type, hlvm::EWorldComponentValueType::Vec3);
				const FWorldVec3 ExpectedLinear{ 0.5F, 0.0F, -1.0F };
				HLVM_TEST_EXPECT_EQ(Linear->Value.Vec3Value, ExpectedLinear);
			}
		}
	}

	const FWorldRngStreamState* GameplayState = FindStream(Loaded, "gameplay");
	HLVM_TEST_EXPECT_TRUE(GameplayState != nullptr);
	if (GameplayState != nullptr)
	{
		HLVM_TEST_EXPECT_EQ(GameplayState->Seed, Original.RngStreams[0].Seed);
		HLVM_TEST_EXPECT_EQ(GameplayState->State, Original.RngStreams[0].State);
	}

	HLVM_TEST_EXPECT_EQ(Loaded.PendingLoads[0].AssetPath, FString(TXT("Textures/Rock_A.dds")));
	HLVM_TEST_EXPECT_EQ(Loaded.PendingLoads[0].Status, FString(TXT("in_flight")));
	HLVM_TEST_EXPECT_EQ(Loaded.PendingLoads[1].AssetPath, FString(TXT("Meshes/Tree_B.mesh")));

	// Round-trip core evidence: the derived per-tick hash is byte-identical.
	HLVM_TEST_EXPECT_EQ(Loaded.TickHash, Original.TickHash);
	HLVM_TEST_EXPECT_EQ(hlvm::FWorldSnapshotIO::ComputeStateHash(Loaded),
		hlvm::FWorldSnapshotIO::ComputeStateHash(Original));
	HLVM_TEST_EXPECT_EQ(hlvm::FWorldSnapshotIO::ComputeTickHash(Loaded),
		hlvm::FWorldSnapshotIO::ComputeTickHash(Original));

	// RNG state is resumable: the restored graph produces the same next draw.
	hlvm::FRngStreamGraph Restored(Loaded.RootSeed);
	const TUINT32 RestoredGameplay = Restored.CreateStream("gameplay");
	if (GameplayState != nullptr)
	{
		Restored.SetStreamState(RestoredGameplay, GameplayState->State);
	}
	HLVM_TEST_EXPECT_EQ(Restored.NextUInt64(RestoredGameplay), Graph.NextUInt64(GameplayStream));

	HLVM_LOG(LogTest, info, TXT("snapshot-roundtrip tick={} hash=0x{:016X} entities={} streams={}"),
		Loaded.TickIndex, Loaded.TickHash, static_cast<TUINT64>(Loaded.Entities.size()),
		static_cast<TUINT64>(Loaded.RngStreams.size()));
}

RECORD(test_snapshot_string_roundtrip_is_stable, true)
{
	FWorldSnapshot Original;
	hlvm::FRngStreamGraph Graph;
	TUINT32 GameplayStream = 0;
	BuildWorld(Original, Graph, GameplayStream);

	FString Json;
	HLVM_TEST_EXPECT_TRUE(hlvm::FWorldSnapshotIO::SerializeToString(Original, Json));
	HLVM_TEST_EXPECT_TRUE(Json.size() > 0);

	FWorldSnapshot Loaded;
	HLVM_TEST_EXPECT_TRUE(hlvm::FWorldSnapshotIO::DeserializeFromString(Json, Loaded));
	HLVM_TEST_EXPECT_EQ(Loaded.TickHash, Original.TickHash);

	FString JsonAgain;
	HLVM_TEST_EXPECT_TRUE(hlvm::FWorldSnapshotIO::SerializeToString(Loaded, JsonAgain));
	HLVM_TEST_EXPECT_EQ(JsonAgain, Json);

	// A malformed document is rejected without throwing.
	FWorldSnapshot Rejected;
	HLVM_TEST_EXPECT_FALSE(hlvm::FWorldSnapshotIO::DeserializeFromString(FString(TXT("{}")), Rejected));
}
