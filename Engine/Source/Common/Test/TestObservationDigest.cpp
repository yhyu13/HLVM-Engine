/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestObservationDigest — L2 behaviour tests for AI-MISS-1 / FR-011.
 *
 * Proves that a 1200-entity world produces a valid JSON digest under a
 * configurable byte budget, containing the nearest entities, the camera frame,
 * and the most recent events, and that an over-tight budget degrades to a
 * smaller valid document instead of truncating mid-JSON.
 */

#include "Test.h"

#include "World/ObservationDigest.h"
#include "World/WorldSnapshot.h"

#include <rapidjson/document.h>

#include <chrono>
#include <cmath>
#include <string>

DECLARE_LOG_CATEGORY(LogTest)

using namespace hlvm;

namespace
{
	constexpr TUINT32 kEntityCount = 1200;
	constexpr TUINT32 kEventCount = 20;

	FWorldSnapshot MakeLargeWorld()
	{
		FWorldSnapshot Snapshot;
		Snapshot.TickIndex = 500;
		Snapshot.RootSeed = 0xABCDEF01u;
		Snapshot.Camera.Location = FWorldVec3{ 0.0F, 0.0F, 0.0F };
		Snapshot.Camera.Target = FWorldVec3{ 0.0F, 0.0F, -1.0F };
		Snapshot.Camera.FieldOfViewDegrees = 60.0F;

		Snapshot.Entities.reserve(kEntityCount);
		for (TUINT32 Index = 0; Index < kEntityCount; ++Index)
		{
			const double Angle = static_cast<double>(Index) * 0.01;
			const double Radius = 1.0 + (static_cast<double>(Index) * 0.1);
			const TFLOAT X = static_cast<TFLOAT>(std::cos(Angle) * Radius);
			const TFLOAT Z = static_cast<TFLOAT>(std::sin(Angle) * Radius);

			FWorldEntity Entity;
			Entity.Id = 1000u + Index;
			Entity.Name = FString::Format(TXT("Entity_{}"), Index);
			Entity.Transform.Location = FWorldVec3{ X, 0.0F, Z };

			FWorldComponent Health;
			Health.Type = TXT("Health");
			Health.Fields.push_back(FWorldComponentField{ TXT("value"),
				FWorldComponentValue::MakeInt(static_cast<TINT64>(Index)) });
			Entity.Components.push_back(Health);

			Snapshot.Entities.push_back(Entity);
		}

		return Snapshot;
	}

	TVector<FWorldEventRecord> MakeRecentEvents()
	{
		TVector<FWorldEventRecord> Events;
		Events.reserve(kEventCount);
		for (TUINT32 Index = 0; Index < kEventCount; ++Index)
		{
			FWorldEventRecord Event;
			Event.Tick = 100u + Index;
			Event.Sequence = Index;
			Event.Type = (Index % 2u == 0u) ? FString(TXT("spawn")) : FString(TXT("hit"));
			Event.Message = FString::Format(TXT("event-{}:"), Index);
			for (int Pad = 0; Pad < 200; ++Pad)
			{
				Event.Message.push_back(TXT('x'));
			}
			Events.push_back(Event);
		}
		return Events;
	}

	bool ParseDigest(const FObservationDigestResult& Result, rapidjson::Document& OutDocument)
	{
		OutDocument.Parse(Result.Json.ToCharCStr(), Result.Json.size());
		return !OutDocument.HasParseError() && OutDocument.IsObject();
	}
} // namespace

RECORD(test_observation_digest_bounded_nearest_and_events, true)
{
	const FWorldSnapshot World = MakeLargeWorld();
	const TVector<FWorldEventRecord> Events = MakeRecentEvents();

	FWorldCameraFrame Frame;
	Frame.Location = World.Camera.Location;
	Frame.Target = World.Camera.Target;
	Frame.FieldOfViewDegrees = World.Camera.FieldOfViewDegrees;

	FObservationDigestOptions Options;
	Options.MaxBytes = 2048;
	Options.NearestEntityCount = 8;
	Options.RecentEventCount = 5;
	Options.MaxStringBytes = 48;
	Options.bIncludeComponents = true;

	const FObservationDigestResult Result =
		hlvm::FObservationDigestBuilder::Build(World, Frame, Events, Options);

	HLVM_TEST_EXPECT_TRUE(Result.bWithinBudget);
	HLVM_TEST_EXPECT_LE(Result.ByteCount, Options.MaxBytes);
	HLVM_TEST_EXPECT_EQ(Result.ByteCount, static_cast<TUINT32>(Result.Json.size()));
	HLVM_TEST_EXPECT_EQ(Result.IncludedEntityCount, static_cast<TUINT32>(8));
	HLVM_TEST_EXPECT_EQ(Result.IncludedEventCount, static_cast<TUINT32>(5));
	HLVM_TEST_EXPECT_LT(Result.ElapsedMilliseconds, 16.0);

	rapidjson::Document Document;
	HLVM_TEST_EXPECT_TRUE(ParseDigest(Result, Document));

	const rapidjson::Value& Nearest = Document["nearest_entities"];
	HLVM_TEST_EXPECT_TRUE(Nearest.IsArray());
	HLVM_TEST_EXPECT_EQ(Nearest.Size(), static_cast<rapidjson::SizeType>(8));

	if (Nearest.IsArray() && Nearest.Size() == 8)
	{
		// The world is a radial fan, so the nearest entity is id 1000.
		HLVM_TEST_EXPECT_EQ(Nearest[0]["id"].GetUint(), 1000u);

		double PreviousDistance = -1.0;
		for (const rapidjson::Value& Entity : Nearest.GetArray())
		{
			const double Distance = Entity["distance"].GetDouble();
			HLVM_TEST_EXPECT_GE(Distance, PreviousDistance);
			PreviousDistance = Distance;
		}
	}

	const rapidjson::Value& Recent = Document["recent_events"];
	HLVM_TEST_EXPECT_TRUE(Recent.IsArray());
	HLVM_TEST_EXPECT_EQ(Recent.Size(), static_cast<rapidjson::SizeType>(5));
	if (Recent.IsArray() && Recent.Size() == 5)
	{
		HLVM_TEST_EXPECT_EQ(Recent[0]["tick"].GetUint64(), static_cast<TUINT64>(115));
		HLVM_TEST_EXPECT_EQ(Recent[4]["tick"].GetUint64(), static_cast<TUINT64>(119));
	}

	HLVM_TEST_EXPECT_TRUE(Document.HasMember("camera_frame"));
	HLVM_TEST_EXPECT_EQ(Document["camera_frame"]["tick"].GetUint64(), static_cast<TUINT64>(500));
	HLVM_TEST_EXPECT_EQ(Document["camera_frame"]["location"][0].GetDouble(), 0.0);
	HLVM_TEST_EXPECT_EQ(Document["camera_frame"]["target"][2].GetDouble(), -1.0);

	HLVM_LOG(LogTest, info,
		TXT("digest bytes={} budget={} entities={} events={} elapsed_ms={:.3f}"),
		Result.ByteCount, Options.MaxBytes, Result.IncludedEntityCount, Result.IncludedEventCount,
		Result.ElapsedMilliseconds);
}

RECORD(test_observation_digest_degrades_under_tight_budget, true)
{
	const FWorldSnapshot World = MakeLargeWorld();
	const TVector<FWorldEventRecord> Events = MakeRecentEvents();

	FObservationDigestOptions Options;
	Options.MaxBytes = 768;
	Options.NearestEntityCount = 32;
	Options.RecentEventCount = 16;
	Options.MaxStringBytes = 24;

	const FObservationDigestResult Result =
		hlvm::FObservationDigestBuilder::Build(World, FWorldCameraFrame{}, Events, Options);

	HLVM_TEST_EXPECT_TRUE(Result.bWithinBudget);
	HLVM_TEST_EXPECT_LE(Result.ByteCount, Options.MaxBytes);
	HLVM_TEST_EXPECT_LT(Result.IncludedEntityCount, static_cast<TUINT32>(32));
	HLVM_TEST_EXPECT_LE(Result.IncludedEventCount, static_cast<TUINT32>(16));
	HLVM_TEST_EXPECT_GT(Result.ByteCount, static_cast<TUINT32>(0));

	rapidjson::Document Document;
	HLVM_TEST_EXPECT_TRUE(ParseDigest(Result, Document));
	HLVM_TEST_EXPECT_EQ(Document["nearest_entities"].Size(),
		static_cast<rapidjson::SizeType>(Result.IncludedEntityCount));
	HLVM_TEST_EXPECT_EQ(Document["recent_events"].Size(),
		static_cast<rapidjson::SizeType>(Result.IncludedEventCount));

	HLVM_LOG(LogTest, info,
		TXT("digest-degraded bytes={} budget={} entities={} events={}"), Result.ByteCount,
		Options.MaxBytes, Result.IncludedEntityCount, Result.IncludedEventCount);
}

RECORD(test_observation_digest_impossible_budget_stays_valid_json, true)
{
	const FWorldSnapshot World = MakeLargeWorld();
	const TVector<FWorldEventRecord> Events = MakeRecentEvents();

	FObservationDigestOptions Options;
	Options.MaxBytes = 32;
	Options.NearestEntityCount = 8;
	Options.RecentEventCount = 5;

	const FObservationDigestResult Result =
		hlvm::FObservationDigestBuilder::Build(World, FWorldCameraFrame{}, Events, Options);

	HLVM_TEST_EXPECT_EQ(Result.bWithinBudget, Result.ByteCount <= Options.MaxBytes);
	HLVM_TEST_EXPECT_EQ(Result.IncludedEntityCount, static_cast<TUINT32>(0));
	HLVM_TEST_EXPECT_EQ(Result.IncludedEventCount, static_cast<TUINT32>(0));

	rapidjson::Document Document;
	HLVM_TEST_EXPECT_TRUE(ParseDigest(Result, Document));
	HLVM_TEST_EXPECT_EQ(Document["nearest_entities"].Size(), static_cast<rapidjson::SizeType>(0));
	HLVM_TEST_EXPECT_EQ(Document["recent_events"].Size(), static_cast<rapidjson::SizeType>(0));
}
