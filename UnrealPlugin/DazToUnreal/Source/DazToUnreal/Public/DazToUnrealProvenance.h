// Copyright 2018-2019 David Vodhanel. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"

class FJsonObject;

/**
 * One Daz store product that contributed files to an export.
 * Read from the "Provenance" array the Daz Studio side writes into the DTU header.
 */
struct DAZTOUNREAL_API FDazProductProvenance
{
	/** Store title of the product, e.g. "dForce Leather Viking Armor for Genesis 9" */
	FString ProductName;
	/** Store the product was bought from, "DAZ 3D" for every product Daz Studio installs itself */
	FString Store;
	/** The store product id / SKU, e.g. "88643". This is the key the read-me URL is built from. */
	FString Token;
	/** Content-database GUID of the product */
	FString Guid;
	/** https://docs.daz3d.com/public/read_me/index/<range>/<token>/start - where the rights basis is re-checked */
	FString ReadMeUrl;
	/** Artist / publisher names as the content database records them. Daz-published products carry "Daz Originals" here, not the creator's handle. */
	TArray<FString> Artists;
	/** Content-relative files of this product that the export used */
	TArray<FString> Files;
	/** True when the Daz Studio side judged the publisher to be Daz Originals */
	bool bDazOriginal = false;
};

/** Everything the DTU said about where an import came from. */
struct DAZTOUNREAL_API FDazImportProvenance
{
	TArray<FDazProductProvenance> Products;
	/** "CMS" (content database), "SupportDSX" (Runtime/Support metadata files), "None" (Daz side looked and found nothing), or empty when the DTU predates provenance. */
	FString Source;
	FString DtuFile;

	bool HasProvenance() const { return Products.Num() > 0; }
	/** Every product is from a publisher listed in UDazToUnrealSettings::LicensedPublisherNames */
	bool AllLicensed() const;
	/** At least one product is NOT from a licensed publisher */
	bool AnyUnlicensed() const;
};

/**
 * Makes the licence basis of a Daz import findable from the imported assets themselves.
 *
 * The Daz Studio bridge resolves every content file the export used to the store product(s) it belongs
 * to and writes them into the DTU header as "Provenance". This class reads that block, stamps the
 * product name / token / publisher / read-me URL onto every asset the import produced as package
 * metadata tags (the same store UEditorAssetLibrary::GetMetadataTag reads), and tells the user - loudly -
 * when an import arrived with no provenance at all or from a publisher the project has no licence for.
 */
class DAZTOUNREAL_API FDazToUnrealProvenance
{
public:
	// Metadata tag names. Multi-product values are joined with " | ".
	static const FName TagProductName;
	static const FName TagProductToken;
	static const FName TagStore;
	static const FName TagArtists;
	static const FName TagProductGuid;
	static const FName TagReadMeUrl;
	static const FName TagDazOriginal;      // "true" | "false" | "mixed" | "unknown"
	static const FName TagProvenanceSource; // as FDazImportProvenance::Source, or "MISSING"
	static const FName TagSourceDtu;
	static const FName TagImportedOn;
	static const FName TagProvenanceJson;   // the full Provenance array, compact JSON, for anything the tags above flatten

	/** Read the "Provenance" / "Provenance Source" header members. Never fails: a DTU without them yields an empty result. */
	static FDazImportProvenance Parse(TSharedPtr<FJsonObject> JsonObject, const FString& DtuFile);

	/** https://docs.daz3d.com/public/read_me/index/88000_88999/88643/start for token 88643. Empty for a non-numeric token. */
	static FString ReadMeUrlForToken(const FString& Token);

	/** True when at least one artist name is in UDazToUnrealSettings::LicensedPublisherNames (case-insensitive). */
	static bool IsLicensedPublisher(const TArray<FString>& Artists);

	/** Register the token / name / publisher / URL tags so the asset registry carries them and they can be queried without loading assets. Call once at module startup. */
	static void RegisterAssetRegistryTags();

	/** Names of every in-memory package under the given long package paths (each path itself and anything below it). Take one before the import to diff against afterwards. */
	static TSet<FName> SnapshotPackages(const TArray<FString>& PackagePaths);

	/**
	 * The assets an import produced: every package under WatchedPaths that did not exist in the Before snapshot,
	 * plus everything under OwnedPath (the import's own folder, so a re-import refreshes the tags too),
	 * plus PrimaryAsset, plus its skeleton / physics asset only when they pass the same test (new under WatchedPaths,
	 * or under OwnedPath) - a pre-existing shared skeleton such as the project's SK_Mannequin is never included.
	 */
	static TArray<UObject*> CollectImportedAssets(const TArray<FString>& WatchedPaths, const FString& OwnedPath, const TSet<FName>& Before, UObject* PrimaryAsset);

	/** Flatten the provenance into tag -> value pairs. */
	static void ProvenanceToTags(const FDazImportProvenance& Provenance, TMap<FName, FString>& OutTags);

	/** Write the tags onto every asset's package metadata. Returns how many assets were stamped. */
	static int32 StampAssets(const TArray<UObject*>& Assets, const FDazImportProvenance& Provenance);

	/** Log the outcome and show an editor notification: green with the product names, red when provenance is missing, amber when a product is not from a licensed publisher. */
	static void Notify(const FDazImportProvenance& Provenance, const FString& AssetName, int32 StampedCount);
};
