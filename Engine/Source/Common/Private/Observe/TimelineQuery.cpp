/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * Implementation of FTimeline (Public/Observe/TimelineQuery.h).
 */

#include "Observe/TimelineQuery.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <string>

namespace hlvm
{
namespace
{
	FString TimelineFromNarrow(const std::string& Value)
	{
		return FString(Value);
	}

	bool TimelineIsBlankLine(const std::string& Line)
	{
		return Line.find_first_not_of(" \t\r\n") == std::string::npos;
	}

	bool TimelineParseUnsigned(const FString& Text, TUINT64& OutValue)
	{
		const char* Begin = Text.ToCharCStr();
		if (Begin == nullptr || Begin[0] == '\0')
		{
			return false;
		}

		char*					End = nullptr;
		const unsigned long long Parsed = std::strtoull(Begin, &End, 10);
		if (End == Begin || End == nullptr || End[0] != '\0')
		{
			return false;
		}

		OutValue = static_cast<TUINT64>(Parsed);
		return true;
	}

	bool TimelineReadString(const rapidjson::Value& Object, const char* Key, FString& OutValue)
	{
		const auto Member = Object.FindMember(Key);
		if (Member == Object.MemberEnd() || !Member->value.IsString())
		{
			return false;
		}

		OutValue = TimelineFromNarrow(std::string(Member->value.GetString(),
			static_cast<size_t>(Member->value.GetStringLength())));
		return true;
	}

	std::string TimelineValueToText(const rapidjson::Value& Value)
	{
		rapidjson::StringBuffer						   Buffer;
		rapidjson::Writer<rapidjson::StringBuffer> Writer(Buffer);
		Value.Accept(Writer);
		return std::string(Buffer.GetString(), Buffer.GetSize());
	}
} // namespace
	FString FTimelineEvent::GetField(const FString& Key) const
	{
		for (const FTelemetryField& Field : Fields)
		{
			if (Field.Key == Key)
			{
				return Field.Value;
			}
		}
		return FString();
	}

	FTimelineEvent FTimeline::Record(TUINT64 Tick, const FTelemetryEvent& Event)
	{
		return Record(Tick, FString(), Event);
	}

	FTimelineEvent FTimeline::Record(TUINT64 Tick, const FString& CorrelationId,
		const FTelemetryEvent& Event)
	{
		FTimelineEvent TimelineEvent;
		TimelineEvent.Tick = Tick;
		TimelineEvent.CorrelationId = CorrelationId;
		TimelineEvent.Type = Event.Type.empty() ? FString(TXT("event")) : Event.Type;
		TimelineEvent.Severity = Event.Severity.empty() ? FString(TXT("info")) : Event.Severity;
		TimelineEvent.Message = Event.Message;
		TimelineEvent.Fields = Event.Fields;

		Append(TimelineEvent);
		return mEvents.back();
	}

	void FTimeline::Append(const FTimelineEvent& Event)
	{
		FTimelineEvent Copy = Event;
		if (Copy.Sequence == 0)
		{
			Copy.Sequence = mNextSequence;
			++mNextSequence;
		}
		else if (Copy.Sequence >= mNextSequence)
		{
			mNextSequence = Copy.Sequence + static_cast<TUINT64>(1);
		}

		mEvents.Add(Copy);
	}

	void FTimeline::Clear()
	{
		mEvents.clear();
		mNextSequence = 1;
	}

	TUINT64 FTimeline::NumEvents() const
	{
		return static_cast<TUINT64>(mEvents.size());
	}

	const TVector<FTimelineEvent>& FTimeline::GetEvents() const
	{
		return mEvents;
	}

	FTimelineQueryResult FTimeline::Query(const FTimelineQuery& InQuery) const
	{
		TVector<TUINT64> Indices;
		Indices.Reserve(mEvents.size());

		for (TUINT64 Index = 0; Index < static_cast<TUINT64>(mEvents.size()); ++Index)
		{
			const FTimelineEvent& Event = mEvents[static_cast<size_t>(Index)];
			if (InQuery.bHasFromTick && Event.Tick < InQuery.FromTick)
			{
				continue;
			}
			if (InQuery.bHasToTick && Event.Tick > InQuery.ToTick)
			{
				continue;
			}
			if (!InQuery.Type.empty() && Event.Type != InQuery.Type)
			{
				continue;
			}
			if (!InQuery.Severity.empty() && Event.Severity != InQuery.Severity)
			{
				continue;
			}
			Indices.Add(Index);
		}

		FTimelineQueryResult Result;
		Result.MatchedEvents = Indices.Num();

		std::sort(Indices.begin(), Indices.end(), [this](TUINT64 Lhs, TUINT64 Rhs)
			{
				const FTimelineEvent& Left = mEvents[static_cast<size_t>(Lhs)];
				const FTimelineEvent& Right = mEvents[static_cast<size_t>(Rhs)];
				if (Left.Tick != Right.Tick)
				{
					return Left.Tick < Right.Tick;
				}
				if (Left.Sequence != Right.Sequence)
				{
					return Left.Sequence < Right.Sequence;
				}
				return Lhs < Rhs;
			});

		if (InQuery.MaxEvents > 0 && Result.MatchedEvents > InQuery.MaxEvents)
		{
			Result.bTruncated = true;
			const TUINT64 Drop = Result.MatchedEvents - InQuery.MaxEvents;
			Indices.erase(Indices.begin(),
				Indices.begin() + static_cast<std::ptrdiff_t>(Drop));
		}

		if (InQuery.bNewestFirst)
		{
			std::reverse(Indices.begin(), Indices.end());
		}

		Result.Events.Reserve(Indices.size());
		for (const TUINT64 Index : Indices)
		{
			Result.Events.Add(mEvents[static_cast<size_t>(Index)]);
		}
		return Result;
	}

	FTimelineQueryResult FTimeline::RecentTail(TUINT64 MaxEvents) const
	{
		FTimelineQuery TailQuery;
		TailQuery.MaxEvents = MaxEvents;
		TailQuery.bNewestFirst = false;
		return Query(TailQuery);
	}

	TINT64 FTimeline::IngestJsonlFile(const FString& FilePath)
	{
		std::ifstream Input(FilePath.ToCharCStr(), std::ios::in | std::ios::binary);
		if (!Input.is_open())
		{
			return -1;
		}

		TVector<FTimelineEvent> ParsedEvents;
		TUINT64					LineNumber = 0;
		std::string				Line;
		while (std::getline(Input, Line))
		{
			++LineNumber;
			if (TimelineIsBlankLine(Line))
			{
				continue;
			}

			rapidjson::Document Document;
			Document.Parse(Line.c_str(), Line.size());
			if (Document.HasParseError() || !Document.IsObject())
			{
				return -1;
			}

			FTimelineEvent Event;
			(void)TimelineReadString(Document, "type", Event.Type);
			(void)TimelineReadString(Document, "severity", Event.Severity);
			(void)TimelineReadString(Document, "message", Event.Message);
			(void)TimelineReadString(Document, "correlation_id", Event.CorrelationId);

			const auto FieldsMember = Document.FindMember("fields");
			if (FieldsMember != Document.MemberEnd() && FieldsMember->value.IsObject())
			{
				const rapidjson::Value& FieldsValue = FieldsMember->value;
				for (auto It = FieldsValue.MemberBegin(); It != FieldsValue.MemberEnd(); ++It)
				{
					FTelemetryField Field;
					Field.Key = TimelineFromNarrow(std::string(It->name.GetString(),
						static_cast<size_t>(It->name.GetStringLength())));
					if (It->value.IsString())
					{
						Field.Value = TimelineFromNarrow(std::string(It->value.GetString(),
							static_cast<size_t>(It->value.GetStringLength())));
					}
					else if (It->value.IsNumber() || It->value.IsBool())
					{
						Field.Value = TimelineFromNarrow(TimelineValueToText(It->value));
					}
					else
					{
						continue;
					}
					Event.Fields.Add(Field);
				}
			}

			bool bHasTick = false;
			const auto TickMember = Document.FindMember("tick");
			if (TickMember != Document.MemberEnd())
			{
				if (TickMember->value.IsUint64())
				{
					Event.Tick = TickMember->value.GetUint64();
					bHasTick = true;
				}
				else if (TickMember->value.IsString())
				{
					const FString TickText = TimelineFromNarrow(std::string(
						TickMember->value.GetString(),
						static_cast<size_t>(TickMember->value.GetStringLength())));
					bHasTick = TimelineParseUnsigned(TickText, Event.Tick);
				}
			}

			if (!bHasTick)
			{
				for (const FTelemetryField& Field : Event.Fields)
				{
					if (Field.Key == FString(TXT("tick"))
						&& TimelineParseUnsigned(Field.Value, Event.Tick))
					{
						bHasTick = true;
						break;
					}
				}
			}

			if (!bHasTick)
			{
				Event.Tick = LineNumber;
			}

			if (Event.Type.empty())
			{
				Event.Type = FString(TXT("event"));
			}
			if (Event.Severity.empty())
			{
				Event.Severity = FString(TXT("info"));
			}

			ParsedEvents.Add(Event);
		}

		for (const FTimelineEvent& Event : ParsedEvents)
		{
			Append(Event);
		}

		return static_cast<TINT64>(ParsedEvents.size());
	}
} // namespace hlvm
