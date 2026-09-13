/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * P0-104: minimal JSON file facade over BitSerializer's RapidJson archive.
 * The installed BitSerializer is v0.80 — the archive lives in
 * `BitSerializer::Json::RapidJson` and objects are mapped with
 * `BitSerializer::KeyValue(key, value)` inside `Serialize(Archive&)`.
 */

#pragma once

#include "Core/String.h"

#include <fstream>

#include <bitserializer/bit_serializer.h>
#include <bitserializer/rapidjson_archive.h>
#include <bitserializer/types/std/vector.h>

namespace FJson
{
	/**
	 * Serialize T (must expose `template <class Archive> void Serialize(Archive&)`)
	 * to a JSON file. Overwrites the target. Returns false when the file
	 * cannot be opened.
	 */
	template <typename T>
	bool Save(const T& Object, const FString& Path)
	{
		std::ofstream Stream(CHARSTR(Path.c_str()), std::ios::trunc | std::ios::binary);
		if (!Stream.is_open())
		{
			return false;
		}
		BitSerializer::SaveObject<BitSerializer::Json::RapidJson::JsonArchive>(Object, Stream);
		return Stream.good();
	}

	/**
	 * Load T from a JSON file. Returns false when the file cannot be opened.
	 */
	template <typename T>
	bool Load(T& Object, const FString& Path)
	{
		std::ifstream Stream(CHARSTR(Path.c_str()), std::ios::binary);
		if (!Stream.is_open())
		{
			return false;
		}
		BitSerializer::LoadObject<BitSerializer::Json::RapidJson::JsonArchive>(Object, Stream);
		return true;
	}
}
