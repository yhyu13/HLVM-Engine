/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestTimelineQuery — L2 contract tests for S5 T-019 / FR-014 / AJ-24.
 *
 * Proves that the timeline records structured events, that a query returns an
 * ordered tail (oldest-first by default, newest-first on request), that filters
 * work, and that a JSONL file emitted by the S2 FEventStream can be ingested
 * and queried back in file order.
 */

#include "Test.h"

#include "Observe/TimelineQuery.h"
#include "Telemetry/EventStream.h"

#include <boost/filesystem.hpp>
#include <boost/system/error_code.hpp>

#include <fstream>
#include <string>
#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

using namespace hlvm;

namespace
{
	FPath MakeTestDirectory(const TCHAR* Name)
	{
		const FPath Directory = FPath::Combine(GExecutableDirectory, FPath(Name));
		boost::system::error_code Ec;
		boost::filesystem::remove_all(Directory.ToCharCStr(), Ec);
		boost::filesystem::create_directories(Directory.ToCharCStr(), Ec);
		return Directory;
	}

	void WriteRawLines(const FPath& File, const std::vector<std::string>& Lines)
	{
		std::ofstream Output(File.ToCharCStr(), std::ios::out | std::ios::trunc);
		for (const std::string& Line : Lines)
		{
			Output << Line << '\n';
		}
	}
} // namespace

RECORD(TimelineQuery_OrderedTail, true)
{
	FTimeline Timeline;
	for (TUINT32 Index = 0; Index < 6u; ++Index)
	{
		FTelemetryEvent Event;
		Event.Type = (Index % 2u == 0u) ? FString(TXT("spawn")) : FString(TXT("damage"));
		Event.Severity = FString(TXT("info"));
		Event.Message = FString::Format(TXT("event-{}"), Index);
		Event.Fields.Add({ FString(TXT("index")), FString::Format(TXT("{}"), Index) });
		(void)Timeline.Record(10u + Index, Event);
	}

	HLVM_TEST_EXPECT_EQ(Timeline.NumEvents(), static_cast<TUINT64>(6));

	FTimelineQuery TailQuery;
	TailQuery.MaxEvents = 3;
	const FTimelineQueryResult Tail = Timeline.Query(TailQuery);

	HLVM_TEST_EXPECT_EQ(Tail.Events.size(), static_cast<size_t>(3));
	HLVM_TEST_EXPECT_TRUE(Tail.bTruncated);
	HLVM_TEST_EXPECT_EQ(Tail.MatchedEvents, static_cast<TUINT64>(6));
	HLVM_TEST_EXPECT_EQ(Tail.Events[0].Tick, static_cast<TUINT64>(13));
	HLVM_TEST_EXPECT_EQ(Tail.Events[1].Tick, static_cast<TUINT64>(14));
	HLVM_TEST_EXPECT_EQ(Tail.Events[2].Tick, static_cast<TUINT64>(15));
	HLVM_TEST_EXPECT_LT(Tail.Events[0].Sequence, Tail.Events[1].Sequence);
	HLVM_TEST_EXPECT_LT(Tail.Events[1].Sequence, Tail.Events[2].Sequence);
	HLVM_TEST_EXPECT_EQ(Tail.Events[0].GetField(FString(TXT("index"))), FString(TXT("3")));
	HLVM_TEST_EXPECT_EQ(Tail.Events[2].Message, FString(TXT("event-5")));
}

RECORD(TimelineQuery_OutOfOrderAppendSortsByTick, true)
{
	FTimeline Timeline;

	FTimelineEvent Late;
	Late.Tick = 30;
	Late.Type = FString(TXT("mark"));
	Late.Message = FString(TXT("late"));

	FTimelineEvent Early;
	Early.Tick = 10;
	Early.Type = FString(TXT("mark"));
	Early.Message = FString(TXT("early"));

	FTimelineEvent Middle;
	Middle.Tick = 20;
	Middle.Type = FString(TXT("mark"));
	Middle.Message = FString(TXT("middle"));

	Timeline.Append(Late);
	Timeline.Append(Early);
	Timeline.Append(Middle);

	const FTimelineQueryResult All = Timeline.RecentTail(0);
	HLVM_TEST_EXPECT_EQ(All.Events.size(), static_cast<size_t>(3));
	HLVM_TEST_EXPECT_EQ(All.Events[0].Tick, static_cast<TUINT64>(10));
	HLVM_TEST_EXPECT_EQ(All.Events[1].Tick, static_cast<TUINT64>(20));
	HLVM_TEST_EXPECT_EQ(All.Events[2].Tick, static_cast<TUINT64>(30));
	HLVM_TEST_EXPECT_FALSE(All.bTruncated);

	const FTimelineQueryResult Tail = Timeline.RecentTail(2);
	HLVM_TEST_EXPECT_EQ(Tail.Events.size(), static_cast<size_t>(2));
	HLVM_TEST_EXPECT_TRUE(Tail.bTruncated);
	HLVM_TEST_EXPECT_EQ(Tail.Events[0].Tick, static_cast<TUINT64>(20));
	HLVM_TEST_EXPECT_EQ(Tail.Events[1].Tick, static_cast<TUINT64>(30));
}

RECORD(TimelineQuery_FiltersAndNewestFirst, true)
{
	FTimeline Timeline;
	for (TUINT32 Index = 0; Index < 6u; ++Index)
	{
		FTelemetryEvent Event;
		Event.Type = (Index % 2u == 0u) ? FString(TXT("spawn")) : FString(TXT("damage"));
		Event.Severity = (Index == 5u) ? FString(TXT("critical")) : FString(TXT("info"));
		Event.Message = FString::Format(TXT("event-{}"), Index);
		(void)Timeline.Record(100u + Index, Event);
	}

	FTimelineQuery DamageQuery;
	DamageQuery.Type = FString(TXT("damage"));
	DamageQuery.bHasFromTick = true;
	DamageQuery.FromTick = 102;
	const FTimelineQueryResult Damage = Timeline.Query(DamageQuery);
	HLVM_TEST_EXPECT_EQ(Damage.Events.size(), static_cast<size_t>(2));
	HLVM_TEST_EXPECT_EQ(Damage.Events[0].Tick, static_cast<TUINT64>(103));
	HLVM_TEST_EXPECT_EQ(Damage.Events[1].Tick, static_cast<TUINT64>(105));

	FTimelineQuery NewestQuery;
	NewestQuery.MaxEvents = 2;
	NewestQuery.bNewestFirst = true;
	const FTimelineQueryResult Newest = Timeline.Query(NewestQuery);
	HLVM_TEST_EXPECT_EQ(Newest.Events.size(), static_cast<size_t>(2));
	HLVM_TEST_EXPECT_EQ(Newest.Events[0].Tick, static_cast<TUINT64>(105));
	HLVM_TEST_EXPECT_EQ(Newest.Events[1].Tick, static_cast<TUINT64>(104));

	FTimelineQuery CriticalQuery;
	CriticalQuery.Severity = FString(TXT("critical"));
	const FTimelineQueryResult Critical = Timeline.Query(CriticalQuery);
	HLVM_TEST_EXPECT_EQ(Critical.Events.size(), static_cast<size_t>(1));
	HLVM_TEST_EXPECT_EQ(Critical.Events[0].Tick, static_cast<TUINT64>(105));
}

RECORD(TimelineQuery_IngestsEventStreamJsonl, true)
{
	const FPath Directory = MakeTestDirectory(TXT("TimelineQueryIngestTest"));
	const FPath File = FPath::Combine(Directory, FPath(TXT("events.jsonl")));

	{
		FEventStream Stream(FString(File.ToCharCStr()), FString(TXT("corr-s5-timeline")));
		HLVM_TEST_EXPECT_TRUE(Stream.IsValid());

		for (TUINT32 Index = 0; Index < 5u; ++Index)
		{
			FTelemetryEvent Event;
			Event.Type = FString(TXT("s2.event"));
			Event.Severity = FString(TXT("info"));
			Event.Message = FString::Format(TXT("ingested-{}"), Index);
			Event.Fields.Add({ FString(TXT("tick")), FString::Format(TXT("{}"), 100u + Index) });
			Event.Fields.Add({ FString(TXT("index")), FString::Format(TXT("{}"), Index) });
			HLVM_TEST_EXPECT_TRUE(Stream.Emit(Event));
		}
	}

	FTimeline Timeline;
	const TINT64 Count = Timeline.IngestJsonlFile(FString(File.ToCharCStr()));
	HLVM_TEST_EXPECT_EQ(Count, static_cast<TINT64>(5));
	HLVM_TEST_EXPECT_EQ(Timeline.NumEvents(), static_cast<TUINT64>(5));

	const FTimelineQueryResult Tail = Timeline.RecentTail(2);
	HLVM_TEST_EXPECT_EQ(Tail.Events.size(), static_cast<size_t>(2));
	HLVM_TEST_EXPECT_EQ(Tail.Events[0].Tick, static_cast<TUINT64>(103));
	HLVM_TEST_EXPECT_EQ(Tail.Events[1].Tick, static_cast<TUINT64>(104));
	HLVM_TEST_EXPECT_EQ(Tail.Events[0].CorrelationId, FString(TXT("corr-s5-timeline")));
	HLVM_TEST_EXPECT_EQ(Tail.Events[0].Type, FString(TXT("s2.event")));
	HLVM_TEST_EXPECT_EQ(Tail.Events[0].GetField(FString(TXT("index"))), FString(TXT("3")));

	HLVM_LOG(LogTest, info, TXT("timeline-ingest events={} tail=[{}, {}] corr={}"),
		Timeline.NumEvents(), Tail.Events[0].Tick, Tail.Events[1].Tick,
		Tail.Events[0].CorrelationId);
}

RECORD(TimelineQuery_MalformedJsonlIsRejectedAtomically, true)
{
	const FPath Directory = MakeTestDirectory(TXT("TimelineQueryMalformedTest"));
	const FPath File = FPath::Combine(Directory, FPath(TXT("mixed.jsonl")));

	std::vector<std::string> Lines;
	Lines.push_back("{\"schema\":\"hlvm.telemetry/1\",\"type\":\"ok\",\"fields\":{\"tick\":\"7\"}}");
	Lines.push_back("{\"schema\":\"hlvm.telemetry/1\",\"type\":\"broken\"");
	WriteRawLines(File, Lines);

	FTimeline Timeline;
	const TINT64 Count = Timeline.IngestJsonlFile(FString(File.ToCharCStr()));
	HLVM_TEST_EXPECT_EQ(Count, static_cast<TINT64>(-1));
	HLVM_TEST_EXPECT_EQ(Timeline.NumEvents(), static_cast<TUINT64>(0));

	HLVM_TEST_EXPECT_EQ(Timeline.IngestJsonlFile(FString(TXT("/nonexistent/s5_timeline.jsonl"))),
		static_cast<TINT64>(-1));
}

RECORD(TimelineQuery_LineNumberFallbackOrdering, true)
{
	const FPath Directory = MakeTestDirectory(TXT("TimelineQueryFallbackTest"));
	const FPath File = FPath::Combine(Directory, FPath(TXT("no_tick.jsonl")));

	std::vector<std::string> Lines;
	Lines.push_back("{\"schema\":\"hlvm.telemetry/1\",\"type\":\"a\",\"message\":\"first\"}");
	Lines.push_back("{\"schema\":\"hlvm.telemetry/1\",\"type\":\"b\",\"message\":\"second\"}");
	WriteRawLines(File, Lines);

	FTimeline Timeline;
	HLVM_TEST_EXPECT_EQ(Timeline.IngestJsonlFile(FString(File.ToCharCStr())),
		static_cast<TINT64>(2));

	const FTimelineQueryResult All = Timeline.RecentTail(0);
	HLVM_TEST_EXPECT_EQ(All.Events.size(), static_cast<size_t>(2));
	HLVM_TEST_EXPECT_EQ(All.Events[0].Tick, static_cast<TUINT64>(1));
	HLVM_TEST_EXPECT_EQ(All.Events[1].Tick, static_cast<TUINT64>(2));
	HLVM_TEST_EXPECT_EQ(All.Events[0].Message, FString(TXT("first")));
	HLVM_TEST_EXPECT_EQ(All.Events[1].Message, FString(TXT("second")));
}
