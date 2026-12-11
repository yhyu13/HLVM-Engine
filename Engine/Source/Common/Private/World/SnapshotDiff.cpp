/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "World/SnapshotDiff.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

namespace hlvm
{
	namespace
	{
		std::string DiffToNarrow(const FString& Value)
		{
			return std::string(Value.ToCharCStr(), Value.size());
		}

		using FFieldKey = std::pair<std::string, std::string>;

		std::string FieldToPath(std::string Field)
		{
			std::replace(Field.begin(), Field.end(), '.', '/');
			return Field;
		}

		std::map<FFieldKey, const FWorldComponentValue*> FlattenComponents(const FWorldEntity& Entity)
		{
			std::map<FFieldKey, const FWorldComponentValue*> Result;
			for (const FWorldComponent& Component : Entity.Components)
			{
				const std::string Type = DiffToNarrow(Component.Type);
				for (const FWorldComponentField& Field : Component.Fields)
				{
					Result.emplace(FFieldKey(Type, DiffToNarrow(Field.Name)), &Field.Value);
				}
			}
			return Result;
		}

		void AddChanged(FSnapshotDiff& Diff, const std::string& Path, bool bEntityScoped, TUINT32 EntityId,
			const std::string& Field, const FWorldComponentValue& OldValue,
			const FWorldComponentValue& NewValue)
		{
			FSnapshotDiffEntry Entry;
			Entry.Kind = ESnapshotDiffKind::Changed;
			Entry.Path = FString(Path);
			Entry.bEntityScoped = bEntityScoped;
			Entry.EntityId = EntityId;
			Entry.Field = FString(Field);
			Entry.bHasOld = true;
			Entry.bHasNew = true;
			Entry.OldValue = OldValue;
			Entry.NewValue = NewValue;
			Diff.Entries.push_back(Entry);
		}

		void AddOneSided(FSnapshotDiff& Diff, ESnapshotDiffKind Kind, const std::string& Path,
			bool bEntityScoped, TUINT32 EntityId, const std::string& Field,
			const FWorldComponentValue& Value)
		{
			FSnapshotDiffEntry Entry;
			Entry.Kind = Kind;
			Entry.Path = FString(Path);
			Entry.bEntityScoped = bEntityScoped;
			Entry.EntityId = EntityId;
			Entry.Field = FString(Field);
			if (Kind == ESnapshotDiffKind::Added)
			{
				Entry.bHasNew = true;
				Entry.NewValue = Value;
			}
			else
			{
				Entry.bHasOld = true;
				Entry.OldValue = Value;
			}
			Diff.Entries.push_back(Entry);
		}

		void CompareScalar(FSnapshotDiff& Diff, const std::string& Path, const std::string& Field,
			const FWorldComponentValue& OldValue, const FWorldComponentValue& NewValue)
		{
			if (OldValue != NewValue)
			{
				AddChanged(Diff, Path, false, 0, Field, OldValue, NewValue);
			}
		}

		void WriteComponentValue(rapidjson::Writer<rapidjson::StringBuffer>& Writer,
			const FWorldComponentValue& Value)
		{
			switch (Value.Type)
			{
			case EWorldComponentValueType::Bool:
				Writer.Bool(Value.BoolValue);
				break;
			case EWorldComponentValueType::Int:
				Writer.Int64(Value.IntValue);
				break;
			case EWorldComponentValueType::Float:
				Writer.Double(static_cast<double>(Value.FloatValue));
				break;
			case EWorldComponentValueType::Vec3:
				Writer.StartArray();
				Writer.Double(static_cast<double>(Value.Vec3Value.X));
				Writer.Double(static_cast<double>(Value.Vec3Value.Y));
				Writer.Double(static_cast<double>(Value.Vec3Value.Z));
				Writer.EndArray();
				break;
			case EWorldComponentValueType::String:
				Writer.String(Value.StringValue.ToCharCStr(),
					static_cast<rapidjson::SizeType>(Value.StringValue.size()));
				break;
			}
		}
	} // namespace

	const char* SnapshotDiffKindName(ESnapshotDiffKind Kind)
	{
		switch (Kind)
		{
		case ESnapshotDiffKind::Added:
			return "added";
		case ESnapshotDiffKind::Removed:
			return "removed";
		case ESnapshotDiffKind::Changed:
			return "changed";
		}
		return "changed";
	}

	FSnapshotDiff FSnapshotDiffer::Diff(const FWorldSnapshot& OldSnapshot, const FWorldSnapshot& NewSnapshot)
	{
		FSnapshotDiff Diff;

		CompareScalar(Diff, "tick_index", "tick_index",
			FWorldComponentValue::MakeInt(static_cast<TINT64>(OldSnapshot.TickIndex)),
			FWorldComponentValue::MakeInt(static_cast<TINT64>(NewSnapshot.TickIndex)));
		CompareScalar(Diff, "root_seed", "root_seed",
			FWorldComponentValue::MakeInt(static_cast<TINT64>(OldSnapshot.RootSeed)),
			FWorldComponentValue::MakeInt(static_cast<TINT64>(NewSnapshot.RootSeed)));

		const auto CompareFloat = [&Diff](const std::string& Path, const std::string& Field, TFLOAT OldValue,
									   TFLOAT NewValue)
		{
			if (OldValue != NewValue)
			{
				AddChanged(Diff, Path, false, 0, Field, FWorldComponentValue::MakeFloat(OldValue),
					FWorldComponentValue::MakeFloat(NewValue));
			}
		};

		CompareFloat("camera.location.x", "camera.location.x", OldSnapshot.Camera.Location.X,
			NewSnapshot.Camera.Location.X);
		CompareFloat("camera.location.y", "camera.location.y", OldSnapshot.Camera.Location.Y,
			NewSnapshot.Camera.Location.Y);
		CompareFloat("camera.location.z", "camera.location.z", OldSnapshot.Camera.Location.Z,
			NewSnapshot.Camera.Location.Z);
		CompareFloat("camera.target.x", "camera.target.x", OldSnapshot.Camera.Target.X,
			NewSnapshot.Camera.Target.X);
		CompareFloat("camera.target.y", "camera.target.y", OldSnapshot.Camera.Target.Y,
			NewSnapshot.Camera.Target.Y);
		CompareFloat("camera.target.z", "camera.target.z", OldSnapshot.Camera.Target.Z,
			NewSnapshot.Camera.Target.Z);
		CompareFloat("camera.fov_degrees", "camera.fov_degrees", OldSnapshot.Camera.FieldOfViewDegrees,
			NewSnapshot.Camera.FieldOfViewDegrees);

		std::map<TUINT32, const FWorldEntity*> OldEntities;
		std::map<TUINT32, const FWorldEntity*> NewEntities;
		for (const FWorldEntity& Entity : OldSnapshot.Entities)
		{
			OldEntities.emplace(Entity.Id, &Entity);
		}
		for (const FWorldEntity& Entity : NewSnapshot.Entities)
		{
			NewEntities.emplace(Entity.Id, &Entity);
		}

		auto CompareEntity = [&Diff](TUINT32 Id, const FWorldEntity& OldEntity, const FWorldEntity& NewEntity)
		{
			const std::string Base = "entities/" + std::to_string(Id);

			if (OldEntity.Name != NewEntity.Name)
			{
				AddChanged(Diff, Base + "/name", true, Id, "name",
					FWorldComponentValue::MakeString(OldEntity.Name),
					FWorldComponentValue::MakeString(NewEntity.Name));
			}

			const auto CompareEntityFloat = [&Diff, &Base, Id](const std::string& Field, TFLOAT OldValue,
										  TFLOAT NewValue)
			{
				if (OldValue != NewValue)
				{
					AddChanged(Diff, Base + "/" + FieldToPath(Field), true, Id, Field,
						FWorldComponentValue::MakeFloat(OldValue),
						FWorldComponentValue::MakeFloat(NewValue));
				}
			};

			CompareEntityFloat("transform.location.x", OldEntity.Transform.Location.X,
				NewEntity.Transform.Location.X);
			CompareEntityFloat("transform.location.y", OldEntity.Transform.Location.Y,
				NewEntity.Transform.Location.Y);
			CompareEntityFloat("transform.location.z", OldEntity.Transform.Location.Z,
				NewEntity.Transform.Location.Z);
			CompareEntityFloat("transform.rotation.x", OldEntity.Transform.Rotation.X,
				NewEntity.Transform.Rotation.X);
			CompareEntityFloat("transform.rotation.y", OldEntity.Transform.Rotation.Y,
				NewEntity.Transform.Rotation.Y);
			CompareEntityFloat("transform.rotation.z", OldEntity.Transform.Rotation.Z,
				NewEntity.Transform.Rotation.Z);
			CompareEntityFloat("transform.scale.x", OldEntity.Transform.Scale.X, NewEntity.Transform.Scale.X);
			CompareEntityFloat("transform.scale.y", OldEntity.Transform.Scale.Y, NewEntity.Transform.Scale.Y);
			CompareEntityFloat("transform.scale.z", OldEntity.Transform.Scale.Z, NewEntity.Transform.Scale.Z);

			const std::map<FFieldKey, const FWorldComponentValue*> OldFields =
				FlattenComponents(OldEntity);
			const std::map<FFieldKey, const FWorldComponentValue*> NewFields =
				FlattenComponents(NewEntity);

			for (const auto& Pair : OldFields)
			{
				const FFieldKey& Key = Pair.first;
				const std::string ComponentPath =
					Base + "/components/" + Key.first + "/" + Key.second;
				const std::string FieldName = "components." + Key.first + "." + Key.second;

				auto NewIt = NewFields.find(Key);
				if (NewIt == NewFields.end())
				{
					AddOneSided(Diff, ESnapshotDiffKind::Removed, ComponentPath, true, Id, FieldName,
						*Pair.second);
				}
				else if (*Pair.second != *NewIt->second)
				{
					AddChanged(Diff, ComponentPath, true, Id, FieldName, *Pair.second,
						*NewIt->second);
				}
			}

			for (const auto& Pair : NewFields)
			{
				if (OldFields.find(Pair.first) == OldFields.end())
				{
					const std::string ComponentPath =
						Base + "/components/" + Pair.first.first + "/" + Pair.first.second;
					const std::string FieldName =
						"components." + Pair.first.first + "." + Pair.first.second;
					AddOneSided(Diff, ESnapshotDiffKind::Added, ComponentPath, true, Id, FieldName,
						*Pair.second);
				}
			}
		};

		for (const auto& Pair : OldEntities)
		{
			auto NewIt = NewEntities.find(Pair.first);
			if (NewIt == NewEntities.end())
			{
				AddOneSided(Diff, ESnapshotDiffKind::Removed,
					"entities/" + std::to_string(Pair.first), true, Pair.first, "entity",
					FWorldComponentValue::MakeString(Pair.second->Name));
			}
			else
			{
				CompareEntity(Pair.first, *Pair.second, *NewIt->second);
			}
		}

		for (const auto& Pair : NewEntities)
		{
			if (OldEntities.find(Pair.first) == OldEntities.end())
			{
				AddOneSided(Diff, ESnapshotDiffKind::Added,
					"entities/" + std::to_string(Pair.first), true, Pair.first, "entity",
					FWorldComponentValue::MakeString(Pair.second->Name));
			}
		}

		std::map<std::string, const FWorldRngStreamState*> OldStreams;
		std::map<std::string, const FWorldRngStreamState*> NewStreams;
		for (const FWorldRngStreamState& Stream : OldSnapshot.RngStreams)
		{
			OldStreams.emplace(DiffToNarrow(Stream.Name), &Stream);
		}
		for (const FWorldRngStreamState& Stream : NewSnapshot.RngStreams)
		{
			NewStreams.emplace(DiffToNarrow(Stream.Name), &Stream);
		}

		auto CompareStreams = [&Diff](const std::string& Name, const FWorldRngStreamState& OldStream,
								 const FWorldRngStreamState& NewStream)
		{
			const std::string Base = "rng_streams/" + Name;
			if (OldStream.Seed != NewStream.Seed)
			{
				AddChanged(Diff, Base + "/seed", false, 0, "rng_streams." + Name + ".seed",
					FWorldComponentValue::MakeInt(static_cast<TINT64>(OldStream.Seed)),
					FWorldComponentValue::MakeInt(static_cast<TINT64>(NewStream.Seed)));
			}
			if (OldStream.State != NewStream.State)
			{
				AddChanged(Diff, Base + "/state", false, 0, "rng_streams." + Name + ".state",
					FWorldComponentValue::MakeInt(static_cast<TINT64>(OldStream.State)),
					FWorldComponentValue::MakeInt(static_cast<TINT64>(NewStream.State)));
			}
		};

		for (const auto& Pair : OldStreams)
		{
			auto NewIt = NewStreams.find(Pair.first);
			if (NewIt == NewStreams.end())
			{
				AddOneSided(Diff, ESnapshotDiffKind::Removed, "rng_streams/" + Pair.first, false, 0,
					"rng_streams." + Pair.first,
					FWorldComponentValue::MakeString(Pair.second->Name));
			}
			else
			{
				CompareStreams(Pair.first, *Pair.second, *NewIt->second);
			}
		}
		for (const auto& Pair : NewStreams)
		{
			if (OldStreams.find(Pair.first) == OldStreams.end())
			{
				AddOneSided(Diff, ESnapshotDiffKind::Added, "rng_streams/" + Pair.first, false, 0,
					"rng_streams." + Pair.first,
					FWorldComponentValue::MakeString(Pair.second->Name));
			}
		}

		std::map<std::string, const FWorldPendingLoad*> OldLoads;
		std::map<std::string, const FWorldPendingLoad*> NewLoads;
		for (const FWorldPendingLoad& Load : OldSnapshot.PendingLoads)
		{
			OldLoads.emplace(DiffToNarrow(Load.AssetPath), &Load);
		}
		for (const FWorldPendingLoad& Load : NewSnapshot.PendingLoads)
		{
			NewLoads.emplace(DiffToNarrow(Load.AssetPath), &Load);
		}

		for (const auto& Pair : OldLoads)
		{
			auto NewIt = NewLoads.find(Pair.first);
			if (NewIt == NewLoads.end())
			{
				AddOneSided(Diff, ESnapshotDiffKind::Removed, "pending_loads/" + Pair.first, false, 0,
					"pending_loads." + Pair.first,
					FWorldComponentValue::MakeString(Pair.second->Status));
			}
			else if (Pair.second->Status != NewIt->second->Status)
			{
				AddChanged(Diff, "pending_loads/" + Pair.first + "/status", false, 0,
					"pending_loads." + Pair.first + ".status",
					FWorldComponentValue::MakeString(Pair.second->Status),
					FWorldComponentValue::MakeString(NewIt->second->Status));
			}
		}
		for (const auto& Pair : NewLoads)
		{
			if (OldLoads.find(Pair.first) == OldLoads.end())
			{
				AddOneSided(Diff, ESnapshotDiffKind::Added, "pending_loads/" + Pair.first, false, 0,
					"pending_loads." + Pair.first,
					FWorldComponentValue::MakeString(Pair.second->Status));
			}
		}

		return Diff;
	}

	bool FSnapshotDiffer::ToJson(const FSnapshotDiff& Diff, FString& OutJson)
	{
		rapidjson::StringBuffer Buffer;
		rapidjson::Writer<rapidjson::StringBuffer> Writer(Buffer);

		Writer.StartObject();
		Writer.Key("schema");
		Writer.String(SchemaId);
		Writer.Key("change_count");
		Writer.Uint(static_cast<unsigned>(Diff.Entries.size()));
		Writer.Key("changes");
		Writer.StartArray();

		for (const FSnapshotDiffEntry& Entry : Diff.Entries)
		{
			Writer.StartObject();
			Writer.Key("kind");
			Writer.String(SnapshotDiffKindName(Entry.Kind));
			Writer.Key("path");
			Writer.String(Entry.Path.ToCharCStr(), static_cast<rapidjson::SizeType>(Entry.Path.size()));
			if (Entry.bEntityScoped)
			{
				Writer.Key("entity");
				Writer.Uint(Entry.EntityId);
			}
			Writer.Key("field");
			Writer.String(Entry.Field.ToCharCStr(), static_cast<rapidjson::SizeType>(Entry.Field.size()));
			Writer.Key("old");
			if (Entry.bHasOld)
			{
				WriteComponentValue(Writer, Entry.OldValue);
			}
			else
			{
				Writer.Null();
			}
			Writer.Key("new");
			if (Entry.bHasNew)
			{
				WriteComponentValue(Writer, Entry.NewValue);
			}
			else
			{
				Writer.Null();
			}
			Writer.EndObject();
		}

		Writer.EndArray();
		Writer.EndObject();

		OutJson = FString(std::string(Buffer.GetString(), Buffer.GetSize()));
		return true;
	}
} // namespace hlvm
