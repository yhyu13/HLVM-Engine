/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * Implementation of FEventStream (Public/Telemetry/EventStream.h).
 */

#include "Telemetry/EventStream.h"

#include "Global.h"

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <boost/filesystem.hpp>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <utility>

namespace
{
	std::string EventStreamToNarrow(const FString& Input)
	{
		return std::string(Input.ToCharCStr(), Input.size());
	}

	bool EventStreamIsSpaceChar(char Value)
	{
		return Value == ' ' || Value == '\t' || Value == '\n' || Value == '\r' || Value == '\v' || Value == '\f';
	}

	/** Characters that may legally precede the first character of a path token. */
	bool EventStreamIsPathDelimiter(char Value)
	{
		switch (Value)
		{
		case ' ':
		case '\t':
		case '\n':
		case '\r':
		case '"':
		case '\'':
		case '(':
		case '[':
		case '{':
		case '<':
		case '=':
		case ',':
		case ':':
		case ';':
			return true;
		default:
			return EventStreamIsSpaceChar(Value);
		}
	}

	/** Characters that terminate an absolute-path token. */
	bool EventStreamIsPathTerminator(char Value)
	{
		switch (Value)
		{
		case '"':
		case '\'':
		case ',':
		case ';':
		case ')':
		case ']':
		case '}':
		case '>':
		case '`':
			return true;
		default:
			return EventStreamIsSpaceChar(Value);
		}
	}

	bool EventStreamIsAsciiLetter(char Value)
	{
		return (Value >= 'A' && Value <= 'Z') || (Value >= 'a' && Value <= 'z');
	}

	std::string EventStreamReplaceAll(std::string Input, const std::string& From, const std::string& To)
	{
		if (From.empty())
		{
			return Input;
		}
		std::string Result;
		Result.reserve(Input.size());
		std::size_t Position = 0;
		while (Position < Input.size())
		{
			const std::size_t Found = Input.find(From, Position);
			if (Found == std::string::npos)
			{
				Result.append(Input, Position, std::string::npos);
				break;
			}
			Result.append(Input, Position, Found - Position);
			Result.append(To);
			Position = Found + From.size();
		}
		return Result;
	}

	bool EventStreamIsHttpSchemeAt(const std::string& Text, std::size_t SlashIndex)
	{
		if (SlashIndex >= 6)
		{
			const bool bHttps = Text.compare(SlashIndex - 6, 6, "https:") == 0;
			if (bHttps)
			{
				return true;
			}
		}
		if (SlashIndex >= 5)
		{
			const bool bHttp = Text.compare(SlashIndex - 5, 5, "http:") == 0;
			if (bHttp)
			{
				return true;
			}
		}
		return false;
	}

	std::string EventStreamMakeIsoTimestamp()
	{
		using SystemClock = std::chrono::system_clock;

		const SystemClock::time_point Now = SystemClock::now();
		const auto					 MsSinceEpoch =
			std::chrono::duration_cast<std::chrono::milliseconds>(Now.time_since_epoch()).count();
		const std::time_t Seconds = static_cast<std::time_t>(MsSinceEpoch / 1000);
		const long long	  Millis = static_cast<long long>(MsSinceEpoch % 1000);

		std::tm Tm{};
#if defined(_WIN32)
		gmtime_s(&Tm, &Seconds);
#else
		gmtime_r(&Seconds, &Tm);
#endif

		char Buffer[40] = {};
		std::snprintf(Buffer, sizeof(Buffer), "%04d-%02d-%02dT%02d:%02d:%02d.%03lldZ",
			Tm.tm_year + 1900, Tm.tm_mon + 1, Tm.tm_mday,
			Tm.tm_hour, Tm.tm_min, Tm.tm_sec, Millis);
		return std::string(Buffer);
	}
} // namespace

namespace hlvm
{
	FEventStream::FEventStream(const FString& OutputPath, const FString& InCorrelationId)
		: mCorrelationId(InCorrelationId.empty() ? MakeCorrelationId() : InCorrelationId)
	{
		if (OutputPath.empty())
		{
			return;
		}

		const boost::filesystem::path Output(OutputPath.ToCharCStr());
		if (Output.has_parent_path())
		{
			boost::system::error_code Ec;
			boost::filesystem::create_directories(Output.parent_path(), Ec);
		}

		mOutput.open(OutputPath.ToCharCStr(), std::ios::out | std::ios::app | std::ios::binary);
		mValid = mOutput.is_open();
	}

	FEventStream::~FEventStream()
	{
		std::lock_guard<std::mutex> Lock(mMutex);
		if (mOutput.is_open())
		{
			mOutput.flush();
			mOutput.close();
		}
	}

	bool FEventStream::Emit(const FTelemetryEvent& Event)
	{
		const std::string Timestamp = EventStreamMakeIsoTimestamp();
		const std::string Correlation = EventStreamToNarrow(Redact(mCorrelationId));
		const std::string Type = EventStreamToNarrow(Redact(Event.Type.empty() ? FString(TXT("event")) : Event.Type));
		const std::string Severity = EventStreamToNarrow(Redact(Event.Severity));
		const std::string Message = EventStreamToNarrow(Redact(Event.Message));

		rapidjson::StringBuffer						   Buffer;
		rapidjson::Writer<rapidjson::StringBuffer> Writer(Buffer);

		Writer.StartObject();
		Writer.Key("schema");
		Writer.String(SchemaId);
		Writer.Key("timestamp");
		Writer.String(Timestamp.c_str());
		Writer.Key("correlation_id");
		Writer.String(Correlation.c_str());
		Writer.Key("type");
		Writer.String(Type.c_str());
		Writer.Key("severity");
		Writer.String(Severity.c_str());
		Writer.Key("message");
		Writer.String(Message.c_str());

		Writer.Key("fields");
		Writer.StartObject();
		for (const FTelemetryField& Field : Event.Fields)
		{
			const std::string Key = EventStreamToNarrow(Redact(Field.Key));
			const std::string Value = EventStreamToNarrow(Redact(Field.Value));
			Writer.Key(Key.c_str());
			Writer.String(Value.c_str());
		}
		Writer.EndObject();

		Writer.EndObject();

		std::lock_guard<std::mutex> Lock(mMutex);
		if (!mValid || !mOutput.is_open())
		{
			return false;
		}

		mOutput.write(Buffer.GetString(), static_cast<std::streamsize>(Buffer.GetSize()));
		mOutput.put('\n');
		mOutput.flush();
		return mOutput.good();
	}

	void FEventStream::Flush()
	{
		std::lock_guard<std::mutex> Lock(mMutex);
		if (mOutput.is_open())
		{
			mOutput.flush();
		}
	}

	FString FEventStream::MakeCorrelationId()
	{
		static std::atomic<TUINT64> Counter{ 1 };
		const TUINT64				Sequence = Counter.fetch_add(static_cast<TUINT64>(1), std::memory_order_relaxed);
		const auto					Now = std::chrono::steady_clock::now().time_since_epoch();
		const TUINT64 Stamp = static_cast<TUINT64>(
			std::chrono::duration_cast<std::chrono::microseconds>(Now).count());

		char Buffer[48] = {};
		std::snprintf(Buffer, sizeof(Buffer), "corr-%llx-%llx",
			static_cast<unsigned long long>(Stamp), static_cast<unsigned long long>(Sequence));
		return FString(Buffer);
	}

	FString FEventStream::Redact(const FString& Input)
	{
		if (Input.empty())
		{
			return Input;
		}

		std::string Text = EventStreamToNarrow(Input);

		if (!GProjectRoot.empty())
		{
			const std::string Root = GProjectRoot.ToCharCStr();
			if (Root.size() > 1)
			{
				Text = EventStreamReplaceAll(std::move(Text), Root, "$PROJECT_ROOT");
			}
		}

		const std::string RedactedToken = "<redacted-path>";
		std::string		  Result;
		Result.reserve(Text.size());

		std::size_t Index = 0;
		while (Index < Text.size())
		{
			const char Current = Text[Index];
			const bool bDelimiterBefore = (Index == 0) || EventStreamIsPathDelimiter(Text[Index - 1]);

			// Windows drive path (C:\..., C:/...) or UNC path (\\server\share).
			const bool bDrivePath = bDelimiterBefore && EventStreamIsAsciiLetter(Current)
				&& (Index + 2 < Text.size()) && (Text[Index + 1] == ':')
				&& (Text[Index + 2] == '\\' || Text[Index + 2] == '/');
			const bool bUncPath = bDelimiterBefore && (Current == '\\')
				&& (Index + 1 < Text.size()) && (Text[Index + 1] == '\\');

			if (bDrivePath || bUncPath)
			{
				std::size_t End = Index;
				while (End < Text.size() && !EventStreamIsPathTerminator(Text[End]))
				{
					++End;
				}
				Result.append(RedactedToken);
				Index = End;
				continue;
			}

			// POSIX absolute path.
			if (Current == '/' && bDelimiterBefore && !EventStreamIsHttpSchemeAt(Text, Index))
			{
				std::size_t End = Index;
				while (End < Text.size() && !EventStreamIsPathTerminator(Text[End]))
				{
					++End;
				}
				const std::size_t Length = End - Index;
				// A bare "/" or a token already produced by a previous redaction
				// pass is not a path.
				const bool bIsPath = (Length > 1) && (Text[Index] == '/');
				if (bIsPath)
				{
					Result.append(RedactedToken);
					Index = End;
					continue;
				}
			}

			Result.push_back(Current);
			++Index;
		}

		return FString(Result);
	}
} // namespace hlvm
