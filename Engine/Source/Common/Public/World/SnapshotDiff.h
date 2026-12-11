/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * JSON snapshot diff (spec FR-010, SC-003).
 *
 * Compares two FWorldSnapshot values and reports only the fields that actually
 * changed. Collections are matched by stable key (entity id, RNG stream name,
 * pending asset path, component type + field name), so a reordered array does
 * not produce spurious entries.
 *
 * The derived TickHash is intentionally excluded: a one-field change would
 * otherwise produce two entries (the field and its derived hash), and the diff
 * would no longer name "only the changed field".
 *
 * Output (`hlvm.snapshot-diff/1`) is a human- and agent-readable JSON document:
 *
 *   {
 *     "schema": "hlvm.snapshot-diff/1",
 *     "change_count": 1,
 *     "changes": [
 *       {
 *         "kind": "changed",
 *         "path": "entities/7/transform/location.x",
 *         "entity": 7,
 *         "field": "transform.location.x",
 *         "old": 1.0,
 *         "new": 2.0
 *       }
 *     ]
 *   }
 */

#pragma once

#include "Core/String.h"
#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"
#include "World/WorldSnapshot.h"

namespace hlvm
{
	enum class ESnapshotDiffKind : TUINT8
	{
		Added,
		Removed,
		Changed,
	};

	const char* SnapshotDiffKindName(ESnapshotDiffKind Kind);

	struct FSnapshotDiffEntry
	{
		ESnapshotDiffKind Kind = ESnapshotDiffKind::Changed;

		/** Stable machine path, e.g. `entities/7/transform/location.x`. */
		FString Path;

		/** Entity id when the entry is entity-scoped; otherwise 0 and bEntityScoped = false. */
		TUINT32 EntityId = 0;
		bool	bEntityScoped = false;

		/** Field name inside the entity (or the global snapshot), e.g. `transform.location.x`. */
		FString Field;

		bool				   bHasOld = false;
		bool				   bHasNew = false;
		FWorldComponentValue OldValue;
		FWorldComponentValue NewValue;
	};

	struct FSnapshotDiff
	{
		TVector<FSnapshotDiffEntry> Entries;

		HLVM_NODISCARD bool IsEmpty() const
		{
			return Entries.empty();
		}
	};

	class FSnapshotDiffer
	{
	public:
		static constexpr const char* SchemaId = "hlvm.snapshot-diff/1";

		HLVM_NODISCARD static FSnapshotDiff Diff(const FWorldSnapshot& OldSnapshot,
			const FWorldSnapshot& NewSnapshot);

		/** Serialize a diff to compact, stable JSON. */
		HLVM_NODISCARD static bool ToJson(const FSnapshotDiff& Diff, FString& OutJson);
	};
} // namespace hlvm
