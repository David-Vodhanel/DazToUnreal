#pragma once

#include "CoreMinimal.h"

/**
 * Transient "auto-import" switch for the Daz Studio UDP path, plus the list of .dtu files that arrived while it
 * was off.
 *
 * - DazToUnreal.AutoImport (int, default 1). 0 = a UDP arrival is NOT imported; it is recorded as pending and
 *   one Display line is logged. Nothing writes this CVar to an ini, so every editor start begins at 1.
 * - DazToUnreal.PendingImports (string, ";"-separated). A MIRROR of the pending list, written by this module so
 *   another module (CWAssistantToolsets) can read it without linking to DazToUnreal. Setting it by hand has no
 *   effect beyond the next change, which rewrites it.
 * - DazToUnreal.ClearPendingImports (command). Empties the list.
 *
 * Turning AutoImport back on does NOT import the backlog: it changes only what happens to NEW arrivals. A pending
 * entry leaves the list when ImportFromDaz starts for that file, by any route.
 *
 * Game thread only (the core ticker and factory imports both run there).
 */
namespace DazToUnrealAutoImport
{
	/** DazToUnreal.AutoImport != 0. */
	bool IsEnabled();

	/** Records a .dtu that arrived over UDP while auto-import is off, and logs it. Returns the pending count. */
	int32 AddPending(const FString& DtuPath);

	/**
	 * Names the route that is about to call ImportFromDaz ("UDP", "factory: ImportDtu (MCP)", ...). Consumed by
	 * the next NoteImportStarting; a call without one is logged as "direct call (batch / other)".
	 */
	void SetNextRoute(const FString& Route);

	/** Called at the top of ImportFromDaz: logs the route and removes the file from the pending list. */
	void NoteImportStarting(const FString& DtuPath);

	/** Marker a caller passes in UFactory::FactoryCreateFile's Parms to identify an MCP ImportDtu call. */
	extern const TCHAR* const ImportDtuParmsMarker;
}
