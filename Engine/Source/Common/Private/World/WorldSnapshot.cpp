/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "World/WorldSnapshot.h"

#include "Determinism/TickHash.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>

namespace hlvm
{
	namespace
	{
		void FoldString(FTickHasher& Hasher, const FString& Value)
		{
			Hasher.CombineUInt64(static_cast<TUINT64>(Value.size()));
			Hasher.CombineBytes(Value.ToCharCStr(), static_cast<TSIZE>(Value.size()));
		}

		void FoldVec3(FTickHasher& Hasher, const FWorldVec3& Value)
		{
			Hasher.CombineFloat(Value.X);
			Hasher.CombineFloat(Value.Y);
			Hasher.CombineFloat(Value.Z);
		}

		void FoldComponentValue(FTickHasher& Hasher, const FWorldComponentValue& Value)
		{
			Hasher.CombineUInt32(static_cast<TUINT32>(Value.Type));
			switch (Value.Type)
			{
			case EWorldComponentValueType::Bool:
				Hasher.CombineUInt32(Value.BoolValue ? 1u : 0u);
				break;
			case EWorldComponentValueType::Int:
				Hasher.CombineInt64(Value.IntValue);
				break;
			case EWorldComponentValueType::Float:
				Hasher.CombineFloat(Value.FloatValue);
				break;
			case EWorldComponentValueType::Vec3:
				FoldVec3(Hasher, Value.Vec3Value);
				break;
			case EWorldComponentValueType::String:
				FoldString(Hasher, Value.StringValue);
				break;
			}
		}

		const char* ComponentTypeName(EWorldComponentValueType Type)
		{
			switch (Type)
			{
			case EWorldComponentValueType::Bool:
				return "bool";
			case EWorldComponentValueType::Int:
				return "int";
			case EWorldComponentValueType::Float:
				return "float";
			case EWorldComponentValueType::Vec3:
				return "vec3";
			case EWorldComponentValueType::String:
				return "string";
			}
			return "unknown";
		}

		bool ParseComponentTypeName(const std::string& Name, EWorldComponentValueType& OutType)
		{
			if (Name == "bool")
			{
				OutType = EWorldComponentValueType::Bool;
				return true;
			}
			if (Name == "int")
			{
				OutType = EWorldComponentValueType::Int;
				return true;
			}
			if (Name == "float")
			{
				OutType = EWorldComponentValueType::Float;
				return true;
			}
			if (Name == "vec3")
			{
				OutType = EWorldComponentValueType::Vec3;
				return true;
			}
			if (Name == "string")
			{
				OutType = EWorldComponentValueType::String;
				return true;
			}
			return false;
		}

		FString FromNarrow(const std::string& Value)
		{
			return FString(Value);
		}

		void WriteVec3(rapidjson::PrettyWriter<rapidjson::StringBuffer>& Writer, const FWorldVec3& Value)
		{
			Writer.StartObject();
			Writer.Key("x");
			Writer.Double(static_cast<double>(Value.X));
			Writer.Key("y");
			Writer.Double(static_cast<double>(Value.Y));
			Writer.Key("z");
			Writer.Double(static_cast<double>(Value.Z));
			Writer.EndObject();
		}

		void WriteComponentValue(rapidjson::PrettyWriter<rapidjson::StringBuffer>& Writer,
			const FWorldComponentValue& Value)
		{
			Writer.StartObject();
			Writer.Key("type");
			Writer.String(ComponentTypeName(Value.Type));

			Writer.Key("value");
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
				WriteVec3(Writer, Value.Vec3Value);
				break;
			case EWorldComponentValueType::String:
				Writer.String(Value.StringValue.ToCharCStr(),
					static_cast<rapidjson::SizeType>(Value.StringValue.size()));
				break;
			}
			Writer.EndObject();
		}

		bool ReadVec3(const rapidjson::Value& Value, FWorldVec3& Out)
		{
			if (!Value.IsObject())
			{
				return false;
			}

			auto X = Value.FindMember("x");
			auto Y = Value.FindMember("y");
			auto Z = Value.FindMember("z");
			if (X == Value.MemberEnd() || Y == Value.MemberEnd() || Z == Value.MemberEnd()
				|| !X->value.IsNumber() || !Y->value.IsNumber() || !Z->value.IsNumber())
			{
				return false;
			}

			Out.X = static_cast<TFLOAT>(X->value.GetDouble());
			Out.Y = static_cast<TFLOAT>(Y->value.GetDouble());
			Out.Z = static_cast<TFLOAT>(Z->value.GetDouble());
			return true;
		}

		bool ReadString(const rapidjson::Value& Object, const char* Key, FString& Out)
		{
			auto Member = Object.FindMember(Key);
			if (Member == Object.MemberEnd() || !Member->value.IsString())
			{
				return false;
			}

			Out = FromNarrow(std::string(Member->value.GetString(), Member->value.GetStringLength()));
			return true;
		}

		bool ReadUInt64(const rapidjson::Value& Object, const char* Key, TUINT64& Out)
		{
			auto Member = Object.FindMember(Key);
			if (Member == Object.MemberEnd() || !Member->value.IsUint64())
			{
				return false;
			}

			Out = Member->value.GetUint64();
			return true;
		}

		bool ReadComponentValue(const rapidjson::Value& Value, FWorldComponentValue& Out)
		{
			if (!Value.IsObject())
			{
				return false;
			}

			auto Type = Value.FindMember("type");
			auto Content = Value.FindMember("value");
			if (Type == Value.MemberEnd() || !Type->value.IsString() || Content == Value.MemberEnd())
			{
				return false;
			}

			EWorldComponentValueType ParsedType = EWorldComponentValueType::Float;
			if (!ParseComponentTypeName(std::string(Type->value.GetString(), Type->value.GetStringLength()),
					ParsedType))
			{
				return false;
			}

			switch (ParsedType)
			{
			case EWorldComponentValueType::Bool:
				if (!Content->value.IsBool())
				{
					return false;
				}
				Out = FWorldComponentValue::MakeBool(Content->value.GetBool());
				return true;
			case EWorldComponentValueType::Int:
				if (!Content->value.IsInt64() && !Content->value.IsUint64())
				{
					return false;
				}
				Out = FWorldComponentValue::MakeInt(Content->value.IsInt64()
						? Content->value.GetInt64()
						: static_cast<TINT64>(Content->value.GetUint64()));
				return true;
			case EWorldComponentValueType::Float:
				if (!Content->value.IsNumber())
				{
					return false;
				}
				Out = FWorldComponentValue::MakeFloat(static_cast<TFLOAT>(Content->value.GetDouble()));
				return true;
			case EWorldComponentValueType::Vec3:
			{
				FWorldVec3 Vec;
				if (!ReadVec3(Content->value, Vec))
				{
					return false;
				}
				Out = FWorldComponentValue::MakeVec3(Vec);
				return true;
			}
			case EWorldComponentValueType::String:
				if (!Content->value.IsString())
				{
					return false;
				}
				Out = FWorldComponentValue::MakeString(
					FromNarrow(std::string(Content->value.GetString(), Content->value.GetStringLength())));
				return true;
			}
			return false;
		}

		bool ReadTransform(const rapidjson::Value& Value, FWorldTransform& Out)
		{
			if (!Value.IsObject())
			{
				return false;
			}

			auto Location = Value.FindMember("location");
			auto Rotation = Value.FindMember("rotation");
			auto Scale = Value.FindMember("scale");
			if (Location == Value.MemberEnd() || Rotation == Value.MemberEnd() || Scale == Value.MemberEnd())
			{
				return false;
			}

			return ReadVec3(Location->value, Out.Location) && ReadVec3(Rotation->value, Out.Rotation)
				&& ReadVec3(Scale->value, Out.Scale);
		}

		bool ReadCamera(const rapidjson::Value& Value, FWorldCameraFrame& Out)
		{
			if (!Value.IsObject())
			{
				return false;
			}

			auto Location = Value.FindMember("location");
			auto Target = Value.FindMember("target");
			auto Fov = Value.FindMember("fov_degrees");
			if (Location == Value.MemberEnd() || Target == Value.MemberEnd() || Fov == Value.MemberEnd()
				|| !Fov->value.IsNumber())
			{
				return false;
			}

			if (!ReadVec3(Location->value, Out.Location) || !ReadVec3(Target->value, Out.Target))
			{
				return false;
			}

			Out.FieldOfViewDegrees = static_cast<TFLOAT>(Fov->value.GetDouble());
			return true;
		}

		bool ReadTickHash(const rapidjson::Value& Object, TUINT64& Out)
		{
			auto Member = Object.FindMember("tick_hash");
			if (Member == Object.MemberEnd())
			{
				Out = 0;
				return true;
			}
			if (!Member->value.IsString())
			{
				return false;
			}

			const char* Text = Member->value.GetString();
			if (Text[0] == '0' && Text[1] != '\0' && (Text[1] == 'x' || Text[1] == 'X'))
			{
				Out = static_cast<TUINT64>(std::strtoull(Text + 2, nullptr, 16));
			}
			else
			{
				Out = static_cast<TUINT64>(std::strtoull(Text, nullptr, 10));
			}
			return true;
		}
	} // namespace

	void FWorldSnapshotIO::RefreshDerivedHash(FWorldSnapshot& Snapshot)
	{
		Snapshot.TickHash = ComputeTickHash(Snapshot);
	}

	TUINT64 FWorldSnapshotIO::ComputeStateHash(const FWorldSnapshot& Snapshot)
	{
		FTickHasher Hasher;

		Hasher.CombineUInt64(Snapshot.TickIndex);
		Hasher.CombineUInt64(Snapshot.RootSeed);

		FoldVec3(Hasher, Snapshot.Camera.Location);
		FoldVec3(Hasher, Snapshot.Camera.Target);
		Hasher.CombineFloat(Snapshot.Camera.FieldOfViewDegrees);

		Hasher.CombineUInt64(static_cast<TUINT64>(Snapshot.Entities.size()));
		for (const FWorldEntity& Entity : Snapshot.Entities)
		{
			Hasher.CombineUInt32(Entity.Id);
			FoldString(Hasher, Entity.Name);
			FoldVec3(Hasher, Entity.Transform.Location);
			FoldVec3(Hasher, Entity.Transform.Rotation);
			FoldVec3(Hasher, Entity.Transform.Scale);

			Hasher.CombineUInt64(static_cast<TUINT64>(Entity.Components.size()));
			for (const FWorldComponent& Component : Entity.Components)
			{
				FoldString(Hasher, Component.Type);
				Hasher.CombineUInt64(static_cast<TUINT64>(Component.Fields.size()));
				for (const FWorldComponentField& Field : Component.Fields)
				{
					FoldString(Hasher, Field.Name);
					FoldComponentValue(Hasher, Field.Value);
				}
			}
		}

		Hasher.CombineUInt64(static_cast<TUINT64>(Snapshot.RngStreams.size()));
		for (const FWorldRngStreamState& Stream : Snapshot.RngStreams)
		{
			FoldString(Hasher, Stream.Name);
			Hasher.CombineUInt64(Stream.Seed);
			Hasher.CombineUInt64(Stream.State);
		}

		Hasher.CombineUInt64(static_cast<TUINT64>(Snapshot.PendingLoads.size()));
		for (const FWorldPendingLoad& Load : Snapshot.PendingLoads)
		{
			FoldString(Hasher, Load.AssetPath);
			FoldString(Hasher, Load.Status);
		}

		return Hasher.Finish();
	}

	TUINT64 FWorldSnapshotIO::ComputeTickHash(const FWorldSnapshot& Snapshot)
	{
		FTickHashChain Chain(Snapshot.RootSeed);
		return Chain.Advance(Snapshot.TickIndex, ComputeStateHash(Snapshot));
	}

	bool FWorldSnapshotIO::SerializeToString(const FWorldSnapshot& Snapshot, FString& OutJson)
	{
		rapidjson::StringBuffer Buffer;
		rapidjson::PrettyWriter<rapidjson::StringBuffer> Writer(Buffer);
		Writer.SetIndent(' ', 2);

		Writer.StartObject();
		Writer.Key("schema");
		Writer.String(FWorldSnapshot::SchemaId);
		Writer.Key("tick_index");
		Writer.Uint64(Snapshot.TickIndex);
		Writer.Key("root_seed");
		Writer.Uint64(Snapshot.RootSeed);

		char TickHashText[19] = {};
		std::snprintf(TickHashText, sizeof(TickHashText), "0x%016llX",
			static_cast<unsigned long long>(ComputeTickHash(Snapshot)));
		Writer.Key("tick_hash");
		Writer.String(TickHashText);

		Writer.Key("camera");
		Writer.StartObject();
		Writer.Key("location");
		WriteVec3(Writer, Snapshot.Camera.Location);
		Writer.Key("target");
		WriteVec3(Writer, Snapshot.Camera.Target);
		Writer.Key("fov_degrees");
		Writer.Double(static_cast<double>(Snapshot.Camera.FieldOfViewDegrees));
		Writer.EndObject();

		Writer.Key("entities");
		Writer.StartArray();
		for (const FWorldEntity& Entity : Snapshot.Entities)
		{
			Writer.StartObject();
			Writer.Key("id");
			Writer.Uint(Entity.Id);
			Writer.Key("name");
			Writer.String(Entity.Name.ToCharCStr(), static_cast<rapidjson::SizeType>(Entity.Name.size()));

			Writer.Key("transform");
			Writer.StartObject();
			Writer.Key("location");
			WriteVec3(Writer, Entity.Transform.Location);
			Writer.Key("rotation");
			WriteVec3(Writer, Entity.Transform.Rotation);
			Writer.Key("scale");
			WriteVec3(Writer, Entity.Transform.Scale);
			Writer.EndObject();

			Writer.Key("components");
			Writer.StartArray();
			for (const FWorldComponent& Component : Entity.Components)
			{
				Writer.StartObject();
				Writer.Key("type");
				Writer.String(Component.Type.ToCharCStr(),
					static_cast<rapidjson::SizeType>(Component.Type.size()));
				Writer.Key("fields");
				Writer.StartArray();
				for (const FWorldComponentField& Field : Component.Fields)
				{
					Writer.StartObject();
					Writer.Key("name");
					Writer.String(Field.Name.ToCharCStr(),
						static_cast<rapidjson::SizeType>(Field.Name.size()));
					Writer.Key("value");
					WriteComponentValue(Writer, Field.Value);
					Writer.EndObject();
				}
				Writer.EndArray();
				Writer.EndObject();
			}
			Writer.EndArray();
			Writer.EndObject();
		}
		Writer.EndArray();

		Writer.Key("rng_streams");
		Writer.StartArray();
		for (const FWorldRngStreamState& Stream : Snapshot.RngStreams)
		{
			Writer.StartObject();
			Writer.Key("name");
			Writer.String(Stream.Name.ToCharCStr(), static_cast<rapidjson::SizeType>(Stream.Name.size()));
			Writer.Key("seed");
			Writer.Uint64(Stream.Seed);
			Writer.Key("state");
			Writer.Uint64(Stream.State);
			Writer.EndObject();
		}
		Writer.EndArray();

		Writer.Key("pending_loads");
		Writer.StartArray();
		for (const FWorldPendingLoad& Load : Snapshot.PendingLoads)
		{
			Writer.StartObject();
			Writer.Key("asset_path");
			Writer.String(Load.AssetPath.ToCharCStr(),
				static_cast<rapidjson::SizeType>(Load.AssetPath.size()));
			Writer.Key("status");
			Writer.String(Load.Status.ToCharCStr(),
				static_cast<rapidjson::SizeType>(Load.Status.size()));
			Writer.EndObject();
		}
		Writer.EndArray();

		Writer.EndObject();

		OutJson = FromNarrow(std::string(Buffer.GetString(), Buffer.GetSize()));
		return true;
	}

	bool FWorldSnapshotIO::DeserializeFromString(const FString& Json, FWorldSnapshot& OutSnapshot)
	{
		rapidjson::Document Document;
		Document.Parse(Json.ToCharCStr(), Json.size());
		if (Document.HasParseError() || !Document.IsObject())
		{
			return false;
		}

		auto Schema = Document.FindMember("schema");
		if (Schema == Document.MemberEnd() || !Schema->value.IsString())
		{
			return false;
		}
		if (std::strncmp(Schema->value.GetString(), "hlvm.world-snapshot/", 20) != 0)
		{
			return false;
		}

		FWorldSnapshot Parsed;

		if (!ReadUInt64(Document, "tick_index", Parsed.TickIndex)
			|| !ReadUInt64(Document, "root_seed", Parsed.RootSeed))
		{
			return false;
		}

		auto Camera = Document.FindMember("camera");
		if (Camera == Document.MemberEnd() || !ReadCamera(Camera->value, Parsed.Camera))
		{
			return false;
		}

		auto Entities = Document.FindMember("entities");
		auto Streams = Document.FindMember("rng_streams");
		auto Pending = Document.FindMember("pending_loads");
		if (Entities == Document.MemberEnd() || !Entities->value.IsArray()
			|| Streams == Document.MemberEnd() || !Streams->value.IsArray()
			|| Pending == Document.MemberEnd() || !Pending->value.IsArray())
		{
			return false;
		}

		for (const rapidjson::Value& EntityValue : Entities->value.GetArray())
		{
			if (!EntityValue.IsObject())
			{
				return false;
			}

			FWorldEntity Entity;
			auto IdValue = EntityValue.FindMember("id");
			if (IdValue == EntityValue.MemberEnd() || !IdValue->value.IsUint())
			{
				return false;
			}
			Entity.Id = IdValue->value.GetUint();

			if (!ReadString(EntityValue, "name", Entity.Name))
			{
				return false;
			}

			auto TransformValue = EntityValue.FindMember("transform");
			if (TransformValue == EntityValue.MemberEnd()
				|| !ReadTransform(TransformValue->value, Entity.Transform))
			{
				return false;
			}

			auto ComponentsValue = EntityValue.FindMember("components");
			if (ComponentsValue == EntityValue.MemberEnd() || !ComponentsValue->value.IsArray())
			{
				return false;
			}

			for (const rapidjson::Value& ComponentValue : ComponentsValue->value.GetArray())
			{
				if (!ComponentValue.IsObject())
				{
					return false;
				}

				FWorldComponent Component;
				if (!ReadString(ComponentValue, "type", Component.Type))
				{
					return false;
				}

				auto FieldsValue = ComponentValue.FindMember("fields");
				if (FieldsValue == ComponentValue.MemberEnd() || !FieldsValue->value.IsArray())
				{
					return false;
				}

				for (const rapidjson::Value& FieldValue : FieldsValue->value.GetArray())
				{
					if (!FieldValue.IsObject())
					{
						return false;
					}

					FWorldComponentField Field;
					if (!ReadString(FieldValue, "name", Field.Name))
					{
						return false;
					}
					auto ValueValue = FieldValue.FindMember("value");
					if (ValueValue == FieldValue.MemberEnd()
						|| !ReadComponentValue(ValueValue->value, Field.Value))
					{
						return false;
					}
					Component.Fields.push_back(Field);
				}

				Entity.Components.push_back(Component);
			}

			Parsed.Entities.push_back(Entity);
		}

		for (const rapidjson::Value& StreamValue : Streams->value.GetArray())
		{
			if (!StreamValue.IsObject())
			{
				return false;
			}

			FWorldRngStreamState Stream;
			if (!ReadString(StreamValue, "name", Stream.Name)
				|| !ReadUInt64(StreamValue, "seed", Stream.Seed)
				|| !ReadUInt64(StreamValue, "state", Stream.State))
			{
				return false;
			}
			Parsed.RngStreams.push_back(Stream);
		}

		for (const rapidjson::Value& LoadValue : Pending->value.GetArray())
		{
			if (!LoadValue.IsObject())
			{
				return false;
			}

			FWorldPendingLoad Load;
			if (!ReadString(LoadValue, "asset_path", Load.AssetPath)
				|| !ReadString(LoadValue, "status", Load.Status))
			{
				return false;
			}
			Parsed.PendingLoads.push_back(Load);
		}

		TUINT64 StoredTickHash = 0;
		if (!ReadTickHash(Document, StoredTickHash))
		{
			return false;
		}

		const TUINT64 ExpectedTickHash = ComputeTickHash(Parsed);
		if (StoredTickHash != 0 && StoredTickHash != ExpectedTickHash)
		{
			return false;
		}

		Parsed.TickHash = ExpectedTickHash;
		OutSnapshot = Parsed;
		return true;
	}

	bool FWorldSnapshotIO::Save(const FWorldSnapshot& Snapshot, const FString& FilePath)
	{
		FString Json;
		if (!SerializeToString(Snapshot, Json))
		{
			return false;
		}

		std::ofstream Stream(FilePath.ToCharCStr(), std::ios::binary | std::ios::trunc);
		if (!Stream.is_open())
		{
			return false;
		}

		Stream.write(Json.ToCharCStr(), static_cast<std::streamsize>(Json.size()));
		Stream.flush();
		return Stream.good();
	}

	bool FWorldSnapshotIO::Load(FWorldSnapshot& OutSnapshot, const FString& FilePath)
	{
		std::ifstream Stream(FilePath.ToCharCStr(), std::ios::binary);
		if (!Stream.is_open())
		{
			return false;
		}

		const std::string Content((std::istreambuf_iterator<char>(Stream)), std::istreambuf_iterator<char>());
		return DeserializeFromString(FromNarrow(Content), OutSnapshot);
	}

	const FWorldEntity* FWorldSnapshotIO::FindEntity(const FWorldSnapshot& Snapshot, TUINT32 Id)
	{
		for (const FWorldEntity& Entity : Snapshot.Entities)
		{
			if (Entity.Id == Id)
			{
				return &Entity;
			}
		}
		return nullptr;
	}

	FWorldEntity* FWorldSnapshotIO::FindEntity(FWorldSnapshot& Snapshot, TUINT32 Id)
	{
		for (FWorldEntity& Entity : Snapshot.Entities)
		{
			if (Entity.Id == Id)
			{
				return &Entity;
			}
		}
		return nullptr;
	}
} // namespace hlvm
