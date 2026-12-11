/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Replay/ReproCapsule.h"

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
		FString CapsuleFromNarrow(const std::string& Value)
		{
			return FString(Value);
		}

		bool CapsuleReadString(const rapidjson::Value& Object, const char* Key, FString& Out)
		{
			const auto Member = Object.FindMember(Key);
			if (Member == Object.MemberEnd() || !Member->value.IsString())
			{
				return false;
			}
			Out = FString(std::string(Member->value.GetString(),
				static_cast<size_t>(Member->value.GetStringLength())));
			return true;
		}

		bool CapsuleReadUInt64(const rapidjson::Value& Object, const char* Key, TUINT64& Out)
		{
			const auto Member = Object.FindMember(Key);
			if (Member == Object.MemberEnd() || !Member->value.IsUint64())
			{
				return false;
			}
			Out = Member->value.GetUint64();
			return true;
		}

		bool CapsuleReadFloat(const rapidjson::Value& Object, const char* Key, TFLOAT& Out)
		{
			const auto Member = Object.FindMember(Key);
			if (Member == Object.MemberEnd() || !Member->value.IsNumber())
			{
				return false;
			}
			Out = static_cast<TFLOAT>(Member->value.GetDouble());
			return true;
		}

		bool CapsuleReadUInt32(const rapidjson::Value& Object, const char* Key, TUINT32& Out)
		{
			const auto Member = Object.FindMember(Key);
			if (Member == Object.MemberEnd() || !Member->value.IsUint())
			{
				return false;
			}
			Out = Member->value.GetUint();
			return true;
		}

		void CapsuleWriteInputFrame(rapidjson::PrettyWriter<rapidjson::StringBuffer>& Writer,
			const FReplayInputFrame& Frame)
		{
			Writer.StartObject();
			Writer.Key("frame");
			Writer.Uint64(Frame.FrameIndex);
			Writer.Key("move_x");
			Writer.Double(static_cast<double>(Frame.MoveX));
			Writer.Key("move_y");
			Writer.Double(static_cast<double>(Frame.MoveY));
			Writer.Key("look_x");
			Writer.Double(static_cast<double>(Frame.LookX));
			Writer.Key("look_y");
			Writer.Double(static_cast<double>(Frame.LookY));
			Writer.Key("buttons");
			Writer.Uint(Frame.ButtonMask);
			Writer.Key("actions");
			Writer.Uint(Frame.ActionMask);
			Writer.EndObject();
		}

		bool CapsuleReadInputFrame(const rapidjson::Value& Value, FReplayInputFrame& Out)
		{
			if (!Value.IsObject())
			{
				return false;
			}
			return CapsuleReadUInt64(Value, "frame", Out.FrameIndex)
				&& CapsuleReadFloat(Value, "move_x", Out.MoveX)
				&& CapsuleReadFloat(Value, "move_y", Out.MoveY)
				&& CapsuleReadFloat(Value, "look_x", Out.LookX)
				&& CapsuleReadFloat(Value, "look_y", Out.LookY)
				&& CapsuleReadUInt32(Value, "buttons", Out.ButtonMask)
				&& CapsuleReadUInt32(Value, "actions", Out.ActionMask);
		}
	} // namespace

	bool FReproCapsuleIO::Replay(const FReproCapsule& Capsule, FReproCapsuleReplayResult& OutResult)
	{
		OutResult = FReproCapsuleReplayResult{};
		OutResult.ExpectedVerdict = Capsule.ExpectedVerdict;
		OutResult.bInputsPresent = !Capsule.Inputs.empty();

		TVector<TUINT64> ProducedChecksums;
		TUINT64			 FinalChecksum = 0;
		const FInputReplayResult InputResult = FInputPlayback::ReplayAndCollect(
			Capsule.Inputs, Capsule.FrameChecksums, Capsule.RootSeed, ProducedChecksums, FinalChecksum);

		OutResult.bChecksumsMatch = InputResult.bMatched && (FinalChecksum == Capsule.FinalChecksum);
		OutResult.FirstDivergentFrame = InputResult.FirstDivergentFrame;
		OutResult.ComputedFinalChecksum = FinalChecksum;
		OutResult.ComputedSceneTickHash = FWorldSnapshotIO::ComputeTickHash(Capsule.Scene);
		OutResult.bSceneHashMatch = (OutResult.ComputedSceneTickHash == Capsule.Scene.TickHash)
			&& Capsule.Scene.TickHash != 0;

		const bool bReplayOk = OutResult.bInputsPresent && OutResult.bChecksumsMatch
			&& OutResult.bSceneHashMatch;
		OutResult.ComputedVerdict = bReplayOk ? FString(TXT("passed")) : FString(TXT("failed"));
		OutResult.bVerdictMatch = (OutResult.ComputedVerdict == Capsule.ExpectedVerdict);
		return true;
	}

	bool FReproCapsuleIO::SerializeToString(const FReproCapsule& Capsule, FString& OutJson)
	{
		FString SceneJson;
		if (!FWorldSnapshotIO::SerializeToString(Capsule.Scene, SceneJson))
		{
			return false;
		}

		rapidjson::Document SceneDocument;
		SceneDocument.Parse(SceneJson.ToCharCStr(), SceneJson.size());
		if (SceneDocument.HasParseError() || !SceneDocument.IsObject())
		{
			return false;
		}

		rapidjson::StringBuffer							Buffer;
		rapidjson::PrettyWriter<rapidjson::StringBuffer> Writer(Buffer);
		Writer.SetIndent(' ', 2);

		Writer.StartObject();
		Writer.Key("schema");
		Writer.String(FReproCapsule::SchemaId);
		Writer.Key("build_id");
		Writer.String(Capsule.BuildId.ToCharCStr(), static_cast<rapidjson::SizeType>(Capsule.BuildId.size()));
		Writer.Key("test_name");
		Writer.String(Capsule.TestName.ToCharCStr(), static_cast<rapidjson::SizeType>(Capsule.TestName.size()));
		Writer.Key("verdict");
		Writer.String(Capsule.ExpectedVerdict.ToCharCStr(),
			static_cast<rapidjson::SizeType>(Capsule.ExpectedVerdict.size()));
		Writer.Key("failure_class");
		Writer.String(Capsule.FailureClass.ToCharCStr(),
			static_cast<rapidjson::SizeType>(Capsule.FailureClass.size()));
		Writer.Key("root_seed");
		Writer.Uint64(Capsule.RootSeed);

		Writer.Key("scene");
		if (!SceneDocument.Accept(Writer))
		{
			return false;
		}

		Writer.Key("inputs");
		Writer.StartArray();
		for (const FReplayInputFrame& Frame : Capsule.Inputs)
		{
			CapsuleWriteInputFrame(Writer, Frame);
		}
		Writer.EndArray();

		Writer.Key("frame_checksums");
		Writer.StartArray();
		for (const TUINT64 Checksum : Capsule.FrameChecksums)
		{
			Writer.Uint64(Checksum);
		}
		Writer.EndArray();

		Writer.Key("final_checksum");
		Writer.Uint64(Capsule.FinalChecksum);
		Writer.EndObject();

		OutJson = CapsuleFromNarrow(std::string(Buffer.GetString(), Buffer.GetSize()));
		return true;
	}

	bool FReproCapsuleIO::DeserializeFromString(const FString& Json, FReproCapsule& OutCapsule)
	{
		rapidjson::Document Document;
		Document.Parse(Json.ToCharCStr(), Json.size());
		if (Document.HasParseError() || !Document.IsObject())
		{
			return false;
		}

		const auto Schema = Document.FindMember("schema");
		if (Schema == Document.MemberEnd() || !Schema->value.IsString())
		{
			return false;
		}
		if (std::strncmp(Schema->value.GetString(), "hlvm.repro-capsule/", 19) != 0)
		{
			return false;
		}

		FReproCapsule Parsed;
		if (!CapsuleReadString(Document, "build_id", Parsed.BuildId)
			|| !CapsuleReadString(Document, "test_name", Parsed.TestName)
			|| !CapsuleReadString(Document, "verdict", Parsed.ExpectedVerdict)
			|| !CapsuleReadString(Document, "failure_class", Parsed.FailureClass)
			|| !CapsuleReadUInt64(Document, "root_seed", Parsed.RootSeed))
		{
			return false;
		}

		const auto SceneMember = Document.FindMember("scene");
		if (SceneMember == Document.MemberEnd() || !SceneMember->value.IsObject())
		{
			return false;
		}
		rapidjson::StringBuffer						SceneBuffer;
		rapidjson::PrettyWriter<rapidjson::StringBuffer> SceneWriter(SceneBuffer);
		if (!SceneMember->value.Accept(SceneWriter))
		{
			return false;
		}
		const FString SceneJson = CapsuleFromNarrow(std::string(SceneBuffer.GetString(), SceneBuffer.GetSize()));
		if (!FWorldSnapshotIO::DeserializeFromString(SceneJson, Parsed.Scene))
		{
			return false;
		}

		const auto Inputs = Document.FindMember("inputs");
		if (Inputs == Document.MemberEnd() || !Inputs->value.IsArray())
		{
			return false;
		}
		for (const rapidjson::Value& FrameValue : Inputs->value.GetArray())
		{
			FReplayInputFrame Frame;
			if (!CapsuleReadInputFrame(FrameValue, Frame))
			{
				return false;
			}
			Parsed.Inputs.push_back(Frame);
		}

		const auto Checksums = Document.FindMember("frame_checksums");
		if (Checksums == Document.MemberEnd() || !Checksums->value.IsArray())
		{
			return false;
		}
		for (const rapidjson::Value& ChecksumValue : Checksums->value.GetArray())
		{
			if (!ChecksumValue.IsUint64())
			{
				return false;
			}
			Parsed.FrameChecksums.push_back(ChecksumValue.GetUint64());
		}

		if (!CapsuleReadUInt64(Document, "final_checksum", Parsed.FinalChecksum))
		{
			return false;
		}

		OutCapsule = Parsed;
		return true;
	}

	bool FReproCapsuleIO::Save(const FReproCapsule& Capsule, const FString& FilePath)
	{
		FString Json;
		if (!SerializeToString(Capsule, Json))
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

	bool FReproCapsuleIO::Load(FReproCapsule& OutCapsule, const FString& FilePath)
	{
		std::ifstream Stream(FilePath.ToCharCStr(), std::ios::binary);
		if (!Stream.is_open())
		{
			return false;
		}
		const std::string Content((std::istreambuf_iterator<char>(Stream)), std::istreambuf_iterator<char>());
		return DeserializeFromString(CapsuleFromNarrow(Content), OutCapsule);
	}
} // namespace hlvm
