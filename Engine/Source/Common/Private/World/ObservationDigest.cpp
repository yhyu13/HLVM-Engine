/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "World/ObservationDigest.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numeric>
#include <string>
#include <vector>

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

namespace hlvm
{
	namespace
	{
		std::string TruncateUtf8(const FString& Value, TUINT32 MaxBytes)
		{
			std::string Text(Value.ToCharCStr(), Value.size());
			if (Text.size() <= MaxBytes)
			{
				return Text;
			}
			if (MaxBytes == 0)
			{
				return std::string();
			}

			const bool bUseEllipsis = MaxBytes > 3u;
			size_t Cut = bUseEllipsis ? static_cast<size_t>(MaxBytes) - 3u
								 : static_cast<size_t>(MaxBytes);
			// Do not split a UTF-8 continuation byte.
			while (Cut > 0 && (static_cast<TUINT8>(Text[Cut]) & 0xC0u) == 0x80u)
			{
				--Cut;
			}
			Text.resize(Cut);
			if (bUseEllipsis)
			{
				Text.append("...");
			}
			return Text;
		}

		double Round3(double Value)
		{
			return std::round(Value * 1000.0) / 1000.0;
		}

		double DistanceSquared(const FWorldVec3& A, const FWorldVec3& B)
		{
			const double Dx = static_cast<double>(A.X) - static_cast<double>(B.X);
			const double Dy = static_cast<double>(A.Y) - static_cast<double>(B.Y);
			const double Dz = static_cast<double>(A.Z) - static_cast<double>(B.Z);
			return (Dx * Dx) + (Dy * Dy) + (Dz * Dz);
		}

		void WriteVec3Array(rapidjson::Writer<rapidjson::StringBuffer>& Writer, const FWorldVec3& Value)
		{
			Writer.StartArray();
			Writer.Double(Round3(static_cast<double>(Value.X)));
			Writer.Double(Round3(static_cast<double>(Value.Y)));
			Writer.Double(Round3(static_cast<double>(Value.Z)));
			Writer.EndArray();
		}

		std::string BuildJson(const FWorldSnapshot& Snapshot, const FWorldCameraFrame& CameraFrame,
			const std::vector<TUINT32>& EntityOrder, TUINT32 EntityLimit,
			const std::vector<const FWorldEventRecord*>& Events, TUINT32 EventLimit, bool bIncludeComponents,
			const FObservationDigestOptions& Options)
		{
			rapidjson::StringBuffer Buffer;
			rapidjson::Writer<rapidjson::StringBuffer> Writer(Buffer);

			Writer.StartObject();
			Writer.Key("schema");
			Writer.String(FObservationDigestBuilder::SchemaId);
			Writer.Key("tick");
			Writer.Uint64(Snapshot.TickIndex);
			Writer.Key("entity_total");
			Writer.Uint64(static_cast<TUINT64>(Snapshot.Entities.size()));
			Writer.Key("event_total");
			Writer.Uint64(static_cast<TUINT64>(Events.size()));
			Writer.Key("budget_bytes");
			Writer.Uint(Options.MaxBytes);

			Writer.Key("observer");
			WriteVec3Array(Writer, CameraFrame.Location);

			Writer.Key("camera_frame");
			Writer.StartObject();
			Writer.Key("tick");
			Writer.Uint64(Snapshot.TickIndex);
			Writer.Key("location");
			WriteVec3Array(Writer, CameraFrame.Location);
			Writer.Key("target");
			WriteVec3Array(Writer, CameraFrame.Target);
			Writer.Key("fov_degrees");
			Writer.Double(Round3(static_cast<double>(CameraFrame.FieldOfViewDegrees)));
			Writer.EndObject();

			Writer.Key("nearest_entities");
			Writer.StartArray();
			for (TUINT32 Index = 0; Index < EntityLimit && Index < EntityOrder.size(); ++Index)
			{
				const FWorldEntity& Entity = Snapshot.Entities[EntityOrder[Index]];
				const double Distance =
					std::sqrt(DistanceSquared(CameraFrame.Location, Entity.Transform.Location));

				Writer.StartObject();
				Writer.Key("id");
				Writer.Uint(Entity.Id);
				Writer.Key("name");
				const std::string Name = TruncateUtf8(Entity.Name, Options.MaxStringBytes);
				Writer.String(Name.c_str(), static_cast<rapidjson::SizeType>(Name.size()));
				Writer.Key("distance");
				Writer.Double(Round3(Distance));
				Writer.Key("location");
				WriteVec3Array(Writer, Entity.Transform.Location);

				if (bIncludeComponents)
				{
					Writer.Key("components");
					Writer.StartArray();
					for (const FWorldComponent& Component : Entity.Components)
					{
						const std::string Type = TruncateUtf8(Component.Type, Options.MaxStringBytes);
						Writer.String(Type.c_str(), static_cast<rapidjson::SizeType>(Type.size()));
					}
					Writer.EndArray();
				}

				Writer.EndObject();
			}
			Writer.EndArray();

			Writer.Key("recent_events");
			Writer.StartArray();
			const size_t EventStart =
				Events.size() > EventLimit ? Events.size() - static_cast<size_t>(EventLimit) : 0;
			for (size_t Index = EventStart; Index < Events.size(); ++Index)
			{
				const FWorldEventRecord& Event = *Events[Index];
				Writer.StartObject();
				Writer.Key("tick");
				Writer.Uint64(Event.Tick);
				Writer.Key("type");
				const std::string Type = TruncateUtf8(Event.Type, Options.MaxStringBytes);
				Writer.String(Type.c_str(), static_cast<rapidjson::SizeType>(Type.size()));
				Writer.Key("message");
				const std::string Message = TruncateUtf8(Event.Message, Options.MaxStringBytes);
				Writer.String(Message.c_str(), static_cast<rapidjson::SizeType>(Message.size()));
				Writer.EndObject();
			}
			Writer.EndArray();

			Writer.EndObject();
			return std::string(Buffer.GetString(), Buffer.GetSize());
		}
	} // namespace

	FObservationDigestResult FObservationDigestBuilder::Build(const FWorldSnapshot& Snapshot,
		const FWorldCameraFrame& CameraFrame, const TVector<FWorldEventRecord>& RecentEvents,
		const FObservationDigestOptions& Options)
	{
		const auto Start = std::chrono::steady_clock::now();

		std::vector<TUINT32> EntityOrder(Snapshot.Entities.size());
		std::iota(EntityOrder.begin(), EntityOrder.end(), 0u);
		std::sort(EntityOrder.begin(), EntityOrder.end(),
			[&Snapshot, &CameraFrame](TUINT32 Lhs, TUINT32 Rhs)
			{
				const double LhsDistance =
					DistanceSquared(CameraFrame.Location, Snapshot.Entities[Lhs].Transform.Location);
				const double RhsDistance =
					DistanceSquared(CameraFrame.Location, Snapshot.Entities[Rhs].Transform.Location);
				if (LhsDistance != RhsDistance)
				{
					return LhsDistance < RhsDistance;
				}
				return Snapshot.Entities[Lhs].Id < Snapshot.Entities[Rhs].Id;
			});

		std::vector<const FWorldEventRecord*> Events;
		Events.reserve(RecentEvents.size());
		for (const FWorldEventRecord& Event : RecentEvents)
		{
			Events.push_back(&Event);
		}
		std::stable_sort(Events.begin(), Events.end(),
			[](const FWorldEventRecord* Lhs, const FWorldEventRecord* Rhs)
			{
				if (Lhs->Tick != Rhs->Tick)
				{
					return Lhs->Tick < Rhs->Tick;
				}
				return Lhs->Sequence < Rhs->Sequence;
			});

		TUINT32 EntityLimit =
			std::min<TUINT32>(Options.NearestEntityCount, static_cast<TUINT32>(EntityOrder.size()));
		TUINT32 EventLimit =
			std::min<TUINT32>(Options.RecentEventCount, static_cast<TUINT32>(Events.size()));
		bool bIncludeComponents = Options.bIncludeComponents;

		std::string Json;
		for (;;)
		{
			Json = BuildJson(Snapshot, CameraFrame, EntityOrder, EntityLimit, Events, EventLimit,
				bIncludeComponents, Options);
			if (Json.size() <= Options.MaxBytes)
			{
				break;
			}

			if (EntityLimit == 0 && EventLimit == 0)
			{
				if (bIncludeComponents)
				{
					bIncludeComponents = false;
					continue;
				}
				break;
			}

			if (EntityLimit >= EventLimit && EntityLimit > 0)
			{
				EntityLimit = EntityLimit > 64u ? EntityLimit / 2u : EntityLimit - 1u;
			}
			else if (EventLimit > 0)
			{
				EventLimit = EventLimit > 64u ? EventLimit / 2u : EventLimit - 1u;
			}
			else if (EntityLimit > 0)
			{
				EntityLimit = EntityLimit > 64u ? EntityLimit / 2u : EntityLimit - 1u;
			}
		}

		FObservationDigestResult Result;
		Result.Json = FString(Json);
		Result.ByteCount = static_cast<TUINT32>(Json.size());
		Result.bWithinBudget = Json.size() <= Options.MaxBytes;
		Result.IncludedEntityCount = EntityLimit;
		Result.IncludedEventCount = EventLimit;

		const auto End = std::chrono::steady_clock::now();
		Result.ElapsedMilliseconds =
			std::chrono::duration<double, std::milli>(End - Start).count();
		return Result;
	}
} // namespace hlvm
