#include "DazToUnrealAutoImport.h"

#include "DazToUnreal.h"
#include "HAL/IConsoleManager.h"

namespace DazToUnrealAutoImport
{
	const TCHAR* const ImportDtuParmsMarker = TEXT("CWImportDtu");
}

namespace
{
	TAutoConsoleVariable<int32> CVarDazToUnrealAutoImport(
		TEXT("DazToUnreal.AutoImport"),
		1,
		TEXT("1 (default) = a .dtu sent from Daz Studio over UDP is imported as soon as it arrives. ")
		TEXT("0 = it is NOT imported; it is recorded in DazToUnreal.PendingImports for a manual import ")
		TEXT("(CWDazImportToolset.ImportDtu over MCP, or a content-browser import of the .dtu). ")
		TEXT("Transient: never saved, back to 1 on every editor start. Turning it back on does not import the backlog."),
		ECVF_Default);

	TArray<FString> GDazToUnrealPending;
	FString GDazToUnrealNextRoute;

	// Not an FAutoConsoleVariableRef: its GetString() returns its own copy (ConsoleManager.cpp:1882), not the bound
	// FString, so every write goes through Set() (DazToUnrealRewriteMirror).
	TAutoConsoleVariable<FString> CVarDazToUnrealPendingImports(
		TEXT("DazToUnreal.PendingImports"),
		TEXT(""),
		TEXT("Read-only mirror (\";\"-separated) of the .dtu files that arrived over UDP while DazToUnreal.AutoImport was 0 ")
		TEXT("and have not been imported since. Written by DazToUnreal; setting it by hand is overwritten on the next change."),
		ECVF_Default);

	FString DazToUnrealNormalizePath(const FString& InPath)
	{
		FString Path = InPath.TrimStartAndEnd();
		Path.ReplaceInline(TEXT("\\"), TEXT("/"));
		while (Path.Contains(TEXT("//")))
		{
			Path.ReplaceInline(TEXT("//"), TEXT("/"));
		}
		return Path;
	}

	void DazToUnrealRewriteMirror()
	{
		// SetByConsole: the highest priority, so an earlier hand-typed console set cannot make this write be refused.
		CVarDazToUnrealPendingImports->Set(*FString::Join(GDazToUnrealPending, TEXT(";")), ECVF_SetByConsole);
	}

	/** Removes every case-insensitive match; returns true if one was there. */
	bool DazToUnrealRemovePending(const FString& Normalized)
	{
		const int32 Removed = GDazToUnrealPending.RemoveAll([&Normalized](const FString& Entry)
		{
			return Entry.Equals(Normalized, ESearchCase::IgnoreCase);
		});
		if (Removed > 0)
		{
			DazToUnrealRewriteMirror();
		}
		return Removed > 0;
	}

	FAutoConsoleCommand CmdDazToUnrealClearPendingImports(
		TEXT("DazToUnreal.ClearPendingImports"),
		TEXT("Empties DazToUnreal.PendingImports without importing anything."),
		FConsoleCommandDelegate::CreateLambda([]()
		{
			const int32 Count = GDazToUnrealPending.Num();
			GDazToUnrealPending.Reset();
			DazToUnrealRewriteMirror();
			UE_LOG(LogDazToUnreal, Display, TEXT("DazToUnreal: pending imports CLEARED (%d removed, nothing imported)"), Count);
		}));
}

bool DazToUnrealAutoImport::IsEnabled()
{
	return CVarDazToUnrealAutoImport.GetValueOnGameThread() != 0;
}

int32 DazToUnrealAutoImport::AddPending(const FString& DtuPath)
{
	const FString Normalized = DazToUnrealNormalizePath(DtuPath);
	// A re-send moves the entry to the end, so the list stays in arrival order without duplicates.
	DazToUnrealRemovePending(Normalized);
	GDazToUnrealPending.Add(Normalized);
	DazToUnrealRewriteMirror();
	UE_LOG(LogDazToUnreal, Display,
		TEXT("DazToUnreal: AUTO-IMPORT OFF (DazToUnreal.AutoImport=0) - NOT importing %s; pending %d"),
		*Normalized, GDazToUnrealPending.Num());
	return GDazToUnrealPending.Num();
}

void DazToUnrealAutoImport::SetNextRoute(const FString& Route)
{
	GDazToUnrealNextRoute = Route;
}

void DazToUnrealAutoImport::NoteImportStarting(const FString& DtuPath)
{
	const FString Normalized = DazToUnrealNormalizePath(DtuPath);
	const FString Route = GDazToUnrealNextRoute.IsEmpty() ? FString(TEXT("direct call (batch / other)")) : GDazToUnrealNextRoute;
	GDazToUnrealNextRoute.Reset();
	const bool bWasPending = DazToUnrealRemovePending(Normalized);
	UE_LOG(LogDazToUnreal, Display,
		TEXT("DazToUnreal: import STARTING route=%s dtu=%s (was pending: %s; pending now %d; AutoImport=%d)"),
		*Route, *Normalized, bWasPending ? TEXT("yes") : TEXT("no"), GDazToUnrealPending.Num(),
		CVarDazToUnrealAutoImport.GetValueOnGameThread());
}
