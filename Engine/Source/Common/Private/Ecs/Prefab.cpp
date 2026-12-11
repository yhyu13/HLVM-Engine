/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * Text prefab parser and deterministic instantiator.
 *
 * The parser is deliberately small and allocation-light: one line at a time,
 * whitespace-separated tokens with parenthesis-aware grouping so a vector
 * value such as position=(1, 2, 3) stays one token. Numeric parsing uses
 * strtof/strtol with full-consumption and range checks; malformed input sets
 * an error string instead of throwing.
 */

#include "Ecs/Prefab.h"

#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace hlvm
{
	namespace
	{
		std::string Trim(const std::string& Value)
		{
			const std::size_t First = Value.find_first_not_of(" \t\r\n");
			if (First == std::string::npos)
			{
				return std::string();
			}
			const std::size_t Last = Value.find_last_not_of(" \t\r\n");
			return Value.substr(First, Last - First + 1);
		}

		std::string StripComment(const std::string& Line)
		{
			const std::size_t Hash = Line.find('#');
			return Hash == std::string::npos ? Line : Line.substr(0, Hash);
		}

		// Split a line into tokens. Braces are single tokens; parentheses group
		// everything up to the matching ')' into the surrounding token so
		// position=(1, 2, 3) does not split on the spaces after commas.
		std::vector<std::string> TokenizeLine(const std::string& Line)
		{
			std::vector<std::string> Tokens;
			std::size_t Index = 0;
			while (Index < Line.size())
			{
				while (Index < Line.size() && std::isspace(static_cast<unsigned char>(Line[Index])) != 0)
				{
					++Index;
				}
				if (Index >= Line.size())
				{
					break;
				}

				const char First = Line[Index];
				if (First == '#')
				{
					break;
				}
				if (First == '{' || First == '}')
				{
					Tokens.emplace_back(1, First);
					++Index;
					continue;
				}

				const std::size_t Start = Index;
				int Depth = 0;
				while (Index < Line.size())
				{
					const char Current = Line[Index];
					if (Current == '(')
					{
						++Depth;
						++Index;
						continue;
					}
					if (Current == ')')
					{
						if (Depth > 0)
						{
							--Depth;
						}
						++Index;
						continue;
					}
					if (Depth == 0
						&& (std::isspace(static_cast<unsigned char>(Current)) != 0
							|| Current == '{' || Current == '}' || Current == '#'))
					{
						break;
					}
					++Index;
				}
				Tokens.push_back(Line.substr(Start, Index - Start));
			}
			return Tokens;
		}

		bool SplitKeyValue(const std::string& Token, std::string& OutKey, std::string& OutValue)
		{
			const std::size_t Equals = Token.find('=');
			if (Equals == std::string::npos || Equals == 0)
			{
				return false;
			}
			OutKey = Trim(Token.substr(0, Equals));
			OutValue = Trim(Token.substr(Equals + 1));
			return !OutKey.empty() && !OutValue.empty();
		}

		bool ParseFloat(const std::string& Value, TFP32& Out)
		{
			if (Value.empty())
			{
				return false;
			}
			char* End = nullptr;
			errno = 0;
			const TFP32 Parsed = std::strtof(Value.c_str(), &End);
			if (End == Value.c_str() || *End != '\0' || errno == ERANGE)
			{
				return false;
			}
			Out = Parsed;
			return true;
		}

		bool ParseInt32(const std::string& Value, TINT32& Out)
		{
			if (Value.empty())
			{
				return false;
			}
			char* End = nullptr;
			errno = 0;
			const long Parsed = std::strtol(Value.c_str(), &End, 10);
			if (End == Value.c_str() || *End != '\0' || errno == ERANGE)
			{
				return false;
			}
			if (Parsed < static_cast<long>(TINT32_MIN) || Parsed > static_cast<long>(TINT32_MAX))
			{
				return false;
			}
			Out = static_cast<TINT32>(Parsed);
			return true;
		}

		bool ParseVec3(const std::string& Value, FEcsVec3& Out)
		{
			std::string Inner = Trim(Value);
			if (Inner.size() >= 2 && Inner.front() == '(' && Inner.back() == ')')
			{
				Inner = Inner.substr(1, Inner.size() - 2);
			}

			std::vector<std::string> Parts;
			std::size_t Start = 0;
			while (Start <= Inner.size())
			{
				const std::size_t Comma = Inner.find(',', Start);
				if (Comma == std::string::npos)
				{
					Parts.push_back(Trim(Inner.substr(Start)));
					break;
				}
				Parts.push_back(Trim(Inner.substr(Start, Comma - Start)));
				Start = Comma + 1;
			}

			if (Parts.size() != 3u)
			{
				return false;
			}

			TFP32 X = 0.0F;
			TFP32 Y = 0.0F;
			TFP32 Z = 0.0F;
			if (!ParseFloat(Parts[0], X) || !ParseFloat(Parts[1], Y) || !ParseFloat(Parts[2], Z))
			{
				return false;
			}

			Out = FEcsVec3(X, Y, Z);
			return true;
		}

		bool ParseComponent(const std::vector<std::string>& Tokens, FPrefabEntity& Entity, std::string& OutError)
		{
			const std::string& ComponentName = Tokens[0];

			if (ComponentName == "transform")
			{
				FTransformComponent Transform;
				for (std::size_t Index = 1; Index < Tokens.size(); ++Index)
				{
					std::string Key;
					std::string Value;
					if (!SplitKeyValue(Tokens[Index], Key, Value))
					{
						OutError = "invalid transform field '" + Tokens[Index] + "'";
						return false;
					}
					if (Key == "position" || Key == "pos")
					{
						if (!ParseVec3(Value, Transform.Position))
						{
							OutError = "invalid transform position";
							return false;
						}
					}
					else if (Key == "rotation" || Key == "rot")
					{
						if (!ParseVec3(Value, Transform.Rotation))
						{
							OutError = "invalid transform rotation";
							return false;
						}
					}
					else if (Key == "scale")
					{
						if (!ParseVec3(Value, Transform.Scale))
						{
							OutError = "invalid transform scale";
							return false;
						}
					}
					else
					{
						OutError = "unknown transform field '" + Key + "'";
						return false;
					}
				}

				FPrefabComponent Component;
				Component.Kind = FPrefabComponent::EKind::Transform;
				Component.Transform = Transform;
				Entity.Components.push_back(Component);
				return true;
			}

			if (ComponentName == "velocity")
			{
				FVelocityComponent Velocity;
				for (std::size_t Index = 1; Index < Tokens.size(); ++Index)
				{
					std::string Key;
					std::string Value;
					if (!SplitKeyValue(Tokens[Index], Key, Value))
					{
						OutError = "invalid velocity field '" + Tokens[Index] + "'";
						return false;
					}
					if (Key == "linear")
					{
						if (!ParseVec3(Value, Velocity.Linear))
						{
							OutError = "invalid velocity linear";
							return false;
						}
					}
					else
					{
						OutError = "unknown velocity field '" + Key + "'";
						return false;
					}
				}

				FPrefabComponent Component;
				Component.Kind = FPrefabComponent::EKind::Velocity;
				Component.Velocity = Velocity;
				Entity.Components.push_back(Component);
				return true;
			}

			if (ComponentName == "health")
			{
				FHealthComponent Health;
				for (std::size_t Index = 1; Index < Tokens.size(); ++Index)
				{
					std::string Key;
					std::string Value;
					if (!SplitKeyValue(Tokens[Index], Key, Value))
					{
						OutError = "invalid health field '" + Tokens[Index] + "'";
						return false;
					}
					if (Key == "current")
					{
						if (!ParseInt32(Value, Health.Current))
						{
							OutError = "invalid health current";
							return false;
						}
					}
					else if (Key == "max")
					{
						if (!ParseInt32(Value, Health.Max))
						{
							OutError = "invalid health max";
							return false;
						}
					}
					else
					{
						OutError = "unknown health field '" + Key + "'";
						return false;
					}
				}

				FPrefabComponent Component;
				Component.Kind = FPrefabComponent::EKind::Health;
				Component.Health = Health;
				Entity.Components.push_back(Component);
				return true;
			}

			OutError = "unknown component '" + ComponentName + "'";
			return false;
		}
	} // namespace

	FPrefabDocument ParsePrefabText(const std::string& Text)
	{
		FPrefabDocument Document;
		std::istringstream Stream(Text);
		std::string RawLine;
		std::size_t LineNumber = 0;
		bool bInEntity = false;
		bool bExpectBrace = false;
		FPrefabEntity CurrentEntity;

		const auto Fail = [&Document, &LineNumber](const std::string& Message) {
			Document.bSuccess = false;
			Document.Error = "line " + std::to_string(LineNumber) + ": " + Message;
		};

		while (std::getline(Stream, RawLine))
		{
			++LineNumber;
			const std::string Line = Trim(StripComment(RawLine));
			if (Line.empty())
			{
				continue;
			}

			const std::vector<std::string> Tokens = TokenizeLine(Line);
			if (Tokens.empty())
			{
				continue;
			}

			if (bExpectBrace)
			{
				if (Tokens.size() != 1u || Tokens[0] != "{")
				{
					Fail("expected '{' after entity name");
					break;
				}
				bExpectBrace = false;
				bInEntity = true;
				continue;
			}

			if (!bInEntity)
			{
				if (Tokens[0] != "entity")
				{
					Fail("expected 'entity <name>'");
					break;
				}
				if (Tokens.size() < 2u)
				{
					Fail("entity is missing a name");
					break;
				}

				CurrentEntity = FPrefabEntity();
				CurrentEntity.Name = Tokens[1];

				if (Tokens.size() == 2u)
				{
					bExpectBrace = true;
				}
				else if (Tokens.size() == 3u && Tokens[2] == "{")
				{
					bInEntity = true;
				}
				else
				{
					Fail("unexpected tokens after entity name");
					break;
				}
				continue;
			}

			if (Tokens[0] == "}")
			{
				if (Tokens.size() != 1u)
				{
					Fail("unexpected tokens after '}'");
					break;
				}
				Document.Entities.push_back(std::move(CurrentEntity));
				CurrentEntity = FPrefabEntity();
				bInEntity = false;
				continue;
			}

			std::string Error;
			if (!ParseComponent(Tokens, CurrentEntity, Error))
			{
				Fail(Error);
				break;
			}
		}

		if (Document.Error.empty())
		{
			if (bInEntity || bExpectBrace)
			{
				Document.bSuccess = false;
				Document.Error = "unterminated entity";
			}
			else
			{
				Document.bSuccess = true;
			}
		}
		return Document;
	}

	FPrefabInstantiateResult InstantiatePrefab(FEcsWorld& World, const FPrefabDocument& Document)
	{
		FPrefabInstantiateResult Result;
		if (!Document.bSuccess)
		{
			Result.Error = Document.Error;
			return Result;
		}

		RegisterBuiltinEcsComponents(World);

		for (const FPrefabEntity& EntityData : Document.Entities)
		{
			const FEntity Entity = World.CreateEntity();

			FNameComponent NameComponent;
			NameComponent.Value = EntityData.Name;
			World.AddComponent<FNameComponent>(Entity, NameComponent);

			for (const FPrefabComponent& Component : EntityData.Components)
			{
				if (Component.Kind == FPrefabComponent::EKind::Transform)
				{
					World.AddComponent<FTransformComponent>(Entity, Component.Transform);
				}
				else if (Component.Kind == FPrefabComponent::EKind::Velocity)
				{
					World.AddComponent<FVelocityComponent>(Entity, Component.Velocity);
				}
				else if (Component.Kind == FPrefabComponent::EKind::Health)
				{
					World.AddComponent<FHealthComponent>(Entity, Component.Health);
				}
			}

			FPrefabEntityRecord Record;
			Record.Entity = Entity;
			Record.Name = EntityData.Name;
			Result.Entities.push_back(Record);
		}

		Result.bSuccess = true;
		return Result;
	}

	FPrefabInstantiateResult InstantiatePrefabText(FEcsWorld& World, const std::string& Text)
	{
		return InstantiatePrefab(World, ParsePrefabText(Text));
	}
} // namespace hlvm
