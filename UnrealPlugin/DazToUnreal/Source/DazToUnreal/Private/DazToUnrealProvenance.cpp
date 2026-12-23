// Copyright 2018-2019 David Vodhanel. All Rights Reserved.
#include "DazToUnrealProvenance.h"
#include "DazToUnreal.h"
#include "DazToUnrealSettings.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "HAL/PlatformProcess.h"
#include "Misc/DateTime.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "DazToUnrealProvenance"

const FName FDazToUnrealProvenance::TagProductName(TEXT("Daz.ProductName"));
const FName FDazToUnrealProvenance::TagProductToken(TEXT("Daz.ProductToken"));
const FName FDazToUnrealProvenance::TagStore(TEXT("Daz.Store"));
const FName FDazToUnrealProvenance::TagArtists(TEXT("Daz.Artists"));
const FName FDazToUnrealProvenance::TagProductGuid(TEXT("Daz.ProductGuid"));
const FName FDazToUnrealProvenance::TagReadMeUrl(TEXT("Daz.ReadMeUrl"));
const FName FDazToUnrealProvenance::TagDazOriginal(TEXT("Daz.DazOriginal"));
const FName FDazToUnrealProvenance::TagProvenanceSource(TEXT("Daz.ProvenanceSource"));
const FName FDazToUnrealProvenance::TagSourceDtu(TEXT("Daz.SourceDTU"));
const FName FDazToUnrealProvenance::TagImportedOn(TEXT("Daz.ImportedOn"));
const FName FDazToUnrealProvenance::TagProvenanceJson(TEXT("Daz.Provenance"));

namespace DazToUnrealProvenancePrivate
{
	static const TCHAR* ValueSeparator = TEXT(" | ");

	static FString JoinUnique(const TArray<FString>& Values)
	{
		TArray<FString> Unique;
		for (const FString& Value : Values)
		{
			if (!Value.IsEmpty())
			{
				Unique.AddUnique(Value);
			}
		}
		return FString::Join(Unique, ValueSeparator);
	}

	static void ReadStringArray(const TSharedPtr<FJsonObject>& Object, const TCHAR* Field, TArray<FString>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Object->TryGetArrayField(Field, Values) && Values)
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				FString AsString;
				if (Value.IsValid() && Value->TryGetString(AsString) && !AsString.IsEmpty())
				{
					Out.Add(AsString);
				}
			}
		}
	}

	static bool PackageIsUnder(const FString& PackageName, const FString& Path)
	{
		if (Path.IsEmpty())
		{
			return false;
		}
		FString Root = Path;
		while (Root.EndsWith(TEXT("/")))
		{
			Root.LeftChopInline(1);
		}
		return PackageName == Root || PackageName.StartsWith(Root + TEXT("/"));
	}

	static bool PackageIsUnderAny(const FString& PackageName, const TArray<FString>& Paths)
	{
		for (const FString& Path : Paths)
		{
			if (DazToUnrealProvenancePrivate::PackageIsUnder(PackageName, Path))
			{
				return true;
			}
		}
		return false;
	}

	static void ForEachContentPackage(TFunctionRef<void(UPackage*)> Visit)
	{
		ForEachObjectOfClass(UPackage::StaticClass(), [&Visit](UObject* Object)
		{
			UPackage* Package = Cast<UPackage>(Object);
			// Only long package names that can hold a saveable asset; skip the transient package and script packages.
			if (Package && Package != GetTransientPackage() && !Package->HasAnyPackageFlags(PKG_CompiledIn) && Package->GetName().StartsWith(TEXT("/")))
			{
				Visit(Package);
			}
		}, /*bIncludeDerivedClasses*/ false);
	}

	static void AddAsset(TArray<UObject*>& Assets, UObject* Asset)
	{
		if (Asset && !Asset->IsA<UPackage>())
		{
			Assets.AddUnique(Asset);
		}
	}
}

bool FDazImportProvenance::AllLicensed() const
{
	if (Products.Num() == 0)
	{
		return false;
	}
	for (const FDazProductProvenance& Product : Products)
	{
		if (!FDazToUnrealProvenance::IsLicensedPublisher(Product.Artists))
		{
			return false;
		}
	}
	return true;
}

bool FDazImportProvenance::AnyUnlicensed() const
{
	for (const FDazProductProvenance& Product : Products)
	{
		if (!FDazToUnrealProvenance::IsLicensedPublisher(Product.Artists))
		{
			return true;
		}
	}
	return false;
}

FDazImportProvenance FDazToUnrealProvenance::Parse(TSharedPtr<FJsonObject> JsonObject, const FString& DtuFile)
{
	FDazImportProvenance Result;
	Result.DtuFile = DtuFile;
	if (!JsonObject.IsValid())
	{
		return Result;
	}

	// Older DTUs have neither member; TryGet* leaves the result empty and nothing else in the import changes.
	JsonObject->TryGetStringField(TEXT("Provenance Source"), Result.Source);

	const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
	if (!JsonObject->TryGetArrayField(TEXT("Provenance"), Entries) || !Entries)
	{
		return Result;
	}

	for (const TSharedPtr<FJsonValue>& Entry : *Entries)
	{
		const TSharedPtr<FJsonObject>* EntryObject = nullptr;
		if (!Entry.IsValid() || !Entry->TryGetObject(EntryObject) || !EntryObject || !EntryObject->IsValid())
		{
			continue;
		}
		const TSharedPtr<FJsonObject>& Object = *EntryObject;

		FDazProductProvenance Product;
		Object->TryGetStringField(TEXT("Product Name"), Product.ProductName);
		Object->TryGetStringField(TEXT("Store"), Product.Store);
		Object->TryGetStringField(TEXT("Product Token"), Product.Token);
		Object->TryGetStringField(TEXT("Product GUID"), Product.Guid);
		Object->TryGetStringField(TEXT("Read Me URL"), Product.ReadMeUrl);
		Object->TryGetBoolField(TEXT("Daz Original"), Product.bDazOriginal);
		DazToUnrealProvenancePrivate::ReadStringArray(Object, TEXT("Artists"), Product.Artists);
		DazToUnrealProvenancePrivate::ReadStringArray(Object, TEXT("Files"), Product.Files);

		// The URL is derivable from the token; fill it in if the Daz side did not, so the tag is never empty for a known product.
		if (Product.ReadMeUrl.IsEmpty())
		{
			Product.ReadMeUrl = ReadMeUrlForToken(Product.Token);
		}

		// A product with no name and no token tells us nothing; do not let it count as provenance.
		if (Product.ProductName.IsEmpty() && Product.Token.IsEmpty())
		{
			continue;
		}
		Result.Products.Add(MoveTemp(Product));
	}
	return Result;
}

FString FDazToUnrealProvenance::ReadMeUrlForToken(const FString& Token)
{
	if (Token.IsEmpty() || !Token.IsNumeric())
	{
		return FString();
	}
	const int64 TokenValue = FCString::Atoi64(*Token);
	if (TokenValue < 0)
	{
		return FString();
	}
	// docs.daz3d.com groups read-me pages in blocks of one thousand: 88643 -> 88000_88999.
	const int64 RangeStart = (TokenValue / 1000) * 1000;
	return FString::Printf(TEXT("https://docs.daz3d.com/public/read_me/index/%lld_%lld/%lld/start"), RangeStart, RangeStart + 999, TokenValue);
}

bool FDazToUnrealProvenance::IsLicensedPublisher(const TArray<FString>& Artists)
{
	const UDazToUnrealSettings* Settings = GetDefault<UDazToUnrealSettings>();
	for (const FString& Artist : Artists)
	{
		for (const FString& Licensed : Settings->LicensedPublisherNames)
		{
			if (!Licensed.IsEmpty() && Artist.TrimStartAndEnd().Equals(Licensed.TrimStartAndEnd(), ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
	}
	return false;
}

void FDazToUnrealProvenance::RegisterAssetRegistryTags()
{
	// Same mechanism as [/Script/Engine.AssetManagerSettings] MetaDataTagsForAssetRegistry, done in code so the
	// project needs no ini line (UAssetManagerSettings warns about a duplicate if the ini lists them too).
	TSet<FName>& Tags = UObject::GetMetaDataTagsForAssetRegistry();
	for (const FName& Tag : { TagProductName, TagProductToken, TagArtists, TagReadMeUrl, TagDazOriginal, TagProvenanceSource })
	{
		if (!Tags.Contains(Tag))
		{
			Tags.Add(Tag);
		}
	}
}

TSet<FName> FDazToUnrealProvenance::SnapshotPackages(const TArray<FString>& PackagePaths)
{
	TSet<FName> Result;
	DazToUnrealProvenancePrivate::ForEachContentPackage([&](UPackage* Package)
	{
		if (DazToUnrealProvenancePrivate::PackageIsUnderAny(Package->GetName(), PackagePaths))
		{
			Result.Add(Package->GetFName());
		}
	});
	return Result;
}

TArray<UObject*> FDazToUnrealProvenance::CollectImportedAssets(const TArray<FString>& WatchedPaths, const FString& OwnedPath, const TSet<FName>& Before, UObject* PrimaryAsset)
{
	// "Produced by this import" = new since the Before snapshot under a watched folder, or under the import's own folder.
	auto IsProducedByImport = [&WatchedPaths, &OwnedPath, &Before](const UPackage* Package)
	{
		const FString PackageName = Package->GetName();
		const bool bOwned = DazToUnrealProvenancePrivate::PackageIsUnder(PackageName, OwnedPath);
		const bool bNew = !Before.Contains(Package->GetFName()) && DazToUnrealProvenancePrivate::PackageIsUnderAny(PackageName, WatchedPaths);
		return bOwned || bNew;
	};

	TArray<UObject*> Assets;
	DazToUnrealProvenancePrivate::ForEachContentPackage([&](UPackage* Package)
	{
		if (IsProducedByImport(Package))
		{
			DazToUnrealProvenancePrivate::AddAsset(Assets, Package->FindAssetInPackage());
		}
	});

	DazToUnrealProvenancePrivate::AddAsset(Assets, PrimaryAsset);
	if (USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(PrimaryAsset))
	{
		// The mesh's skeleton / physics asset must pass the SAME test. A garment converted onto a pre-existing shared
		// skeleton (Ephemera's /Game/Characters/Mannequins/Meshes/SK_Mannequin) must not be stamped: every import
		// would overwrite that shared asset's provenance, and the last import would win.
		UObject* const Dependents[] = { SkeletalMesh->GetSkeleton(), SkeletalMesh->GetPhysicsAsset() };
		for (UObject* Dependent : Dependents)
		{
			if (Dependent && IsProducedByImport(Dependent->GetOutermost()))
			{
				DazToUnrealProvenancePrivate::AddAsset(Assets, Dependent);
			}
		}
	}
	return Assets;
}

void FDazToUnrealProvenance::ProvenanceToTags(const FDazImportProvenance& Provenance, TMap<FName, FString>& OutTags)
{
	TArray<FString> Names, Tokens, Stores, Artists, Guids, Urls;
	int32 Licensed = 0;
	for (const FDazProductProvenance& Product : Provenance.Products)
	{
		Names.Add(Product.ProductName);
		Tokens.Add(Product.Token);
		Stores.Add(Product.Store);
		Artists.Append(Product.Artists);
		Guids.Add(Product.Guid);
		Urls.Add(Product.ReadMeUrl);
		if (IsLicensedPublisher(Product.Artists))
		{
			++Licensed;
		}
	}

	FString DazOriginal = TEXT("unknown");
	if (Provenance.Products.Num() > 0)
	{
		DazOriginal = Licensed == Provenance.Products.Num() ? TEXT("true") : (Licensed == 0 ? TEXT("false") : TEXT("mixed"));
	}

	OutTags.Add(TagProductName, DazToUnrealProvenancePrivate::JoinUnique(Names));
	OutTags.Add(TagProductToken, DazToUnrealProvenancePrivate::JoinUnique(Tokens));
	OutTags.Add(TagStore, DazToUnrealProvenancePrivate::JoinUnique(Stores));
	OutTags.Add(TagArtists, DazToUnrealProvenancePrivate::JoinUnique(Artists));
	OutTags.Add(TagProductGuid, DazToUnrealProvenancePrivate::JoinUnique(Guids));
	OutTags.Add(TagReadMeUrl, DazToUnrealProvenancePrivate::JoinUnique(Urls));
	OutTags.Add(TagDazOriginal, DazOriginal);
	OutTags.Add(TagProvenanceSource, Provenance.HasProvenance() ? Provenance.Source : FString(TEXT("MISSING")));
	OutTags.Add(TagSourceDtu, Provenance.DtuFile);
	OutTags.Add(TagImportedOn, FDateTime::UtcNow().ToIso8601());

	// Full-fidelity copy: the per-product structure the joined tags above flatten.
	TArray<TSharedPtr<FJsonValue>> Entries;
	for (const FDazProductProvenance& Product : Provenance.Products)
	{
		TSharedPtr<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetStringField(TEXT("Product Name"), Product.ProductName);
		Entry->SetStringField(TEXT("Store"), Product.Store);
		Entry->SetStringField(TEXT("Product Token"), Product.Token);
		Entry->SetStringField(TEXT("Product GUID"), Product.Guid);
		Entry->SetStringField(TEXT("Read Me URL"), Product.ReadMeUrl);
		Entry->SetBoolField(TEXT("Daz Original"), Product.bDazOriginal);
		TArray<TSharedPtr<FJsonValue>> ArtistValues;
		TArray<TSharedPtr<FJsonValue>> FileValues;
		for (const FString& Artist : Product.Artists)
		{
			ArtistValues.Add(MakeShared<FJsonValueString>(Artist));
		}
		for (const FString& File : Product.Files)
		{
			FileValues.Add(MakeShared<FJsonValueString>(File));
		}
		Entry->SetArrayField(TEXT("Artists"), ArtistValues);
		Entry->SetArrayField(TEXT("Files"), FileValues);
		Entries.Add(MakeShared<FJsonValueObject>(Entry));
	}
	FString Json;
	TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json);
	FJsonSerializer::Serialize(Entries, Writer);
	OutTags.Add(TagProvenanceJson, Json);
}

int32 FDazToUnrealProvenance::StampAssets(const TArray<UObject*>& Assets, const FDazImportProvenance& Provenance)
{
	const UDazToUnrealSettings* Settings = GetDefault<UDazToUnrealSettings>();
	if (!Settings->StampProvenanceMetadata)
	{
		return 0;
	}

	TMap<FName, FString> Tags;
	ProvenanceToTags(Provenance, Tags);

	int32 Stamped = 0;
	for (UObject* Asset : Assets)
	{
		UPackage* Package = Asset ? Asset->GetOutermost() : nullptr;
		if (!Package || Package == GetTransientPackage())
		{
			continue;
		}
		// Same store UEditorAssetLibrary::SetMetadataTag writes; it is saved with the package and read back per asset.
#if ENGINE_MAJOR_VERSION >= 5 && ENGINE_MINOR_VERSION >= 6
		FMetaData& MetaData = Package->GetMetaData();
#else
		UMetaData& MetaData = *Package->GetMetaData();
#endif
		for (const TPair<FName, FString>& Tag : Tags)
		{
			MetaData.SetValue(Asset, Tag.Key, *Tag.Value);
		}
		Package->MarkPackageDirty();
		++Stamped;
	}
	return Stamped;
}

namespace DazToUnrealProvenancePrivate
{
	/** Appends, once per editor session, how to demote a provenance log line, read from the settings class so the text follows a rename. */
	static void AppendLogToggleHintOnce(FString& Line, bool& bHinted, const UDazToUnrealSettings* Settings, FName PropertyName)
	{
		if (bHinted)
		{
			return;
		}
		bHinted = true;
		const FProperty* Property = Settings->GetClass()->FindPropertyByName(PropertyName);
		const FString DisplayName = Property ? Property->GetDisplayNameText().ToString() : PropertyName.ToString();
		const FString Category = Property ? Property->GetMetaData(TEXT("Category")) : FString(TEXT("Provenance"));
		Line += FString::Printf(TEXT(" To write this at Log verbosity instead, turn off Project Settings > %s > %s > %s > %s, or set %s=False under [%s] in %s."),
			*Settings->GetCategoryName().ToString(), *Settings->GetSectionText().ToString(), *Category, *DisplayName,
			*PropertyName.ToString(), *Settings->GetClass()->GetPathName(), *FPaths::ConvertRelativePathToFull(Settings->GetDefaultConfigFilename()));
	}
}

void FDazToUnrealProvenance::Notify(const FDazImportProvenance& Provenance, const FString& AssetName, int32 StampedCount)
{
	const UDazToUnrealSettings* Settings = GetDefault<UDazToUnrealSettings>();

	FText Message;
	SNotificationItem::ECompletionState State = SNotificationItem::CS_Success;
	float ExpireSeconds = 8.0f;

	if (!Provenance.HasProvenance())
	{
		// This is the gap the whole feature exists to close. LogMissingProvenanceAsError decides whether it is an Error.
		FString LogLine = FString::Printf(TEXT("Provenance: '%s' imported WITHOUT product provenance (Provenance Source='%s', DTU='%s'). Its licence basis cannot be found from the asset. %d asset(s) tagged %s=MISSING."),
			*AssetName, *Provenance.Source, *Provenance.DtuFile, StampedCount, *TagProvenanceSource.ToString());
		if (Settings->LogMissingProvenanceAsError)
		{
			static bool bHinted = false;
			DazToUnrealProvenancePrivate::AppendLogToggleHintOnce(LogLine, bHinted, Settings, GET_MEMBER_NAME_CHECKED(UDazToUnrealSettings, LogMissingProvenanceAsError));
			UE_LOG(LogDazToUnreal, Error, TEXT("%s"), *LogLine);
		}
		else
		{
			UE_LOG(LogDazToUnreal, Log, TEXT("%s"), *LogLine);
		}
		if (!Settings->WarnOnMissingProvenance)
		{
			return;
		}
		const FString SourceText = Provenance.Source.IsEmpty() ? FString(TEXT("DTU has no Provenance block")) : Provenance.Source;
		Message = FText::Format(LOCTEXT("MissingProvenance", "{0}: imported WITHOUT product provenance.\nNo product / publisher / licence basis reached Unreal ({1}).\nUpdate the Daz Studio bridge, or record the product by hand."),
			FText::FromString(AssetName), FText::FromString(SourceText));
		State = SNotificationItem::CS_Fail;
		ExpireSeconds = 20.0f;
	}
	else
	{
		TArray<FString> Lines;
		for (const FDazProductProvenance& Product : Provenance.Products)
		{
			const bool bLicensed = IsLicensedPublisher(Product.Artists);
			const FString Line = FString::Printf(TEXT("%s (%s) by %s%s"), *Product.ProductName, *Product.Token, *FString::Join(Product.Artists, TEXT(", ")), bLicensed ? TEXT("") : TEXT("  <- NOT a licensed publisher"));
			Lines.Add(Line);
			FString LogLine = FString::Printf(TEXT("Provenance: '%s' <- %s store=%s guid=%s %s"), *AssetName, *Line, *Product.Store, *Product.Guid, *Product.ReadMeUrl);
			if (!bLicensed && Settings->LogUnlicensedPublisherAsWarning)
			{
				static bool bHinted = false;
				DazToUnrealProvenancePrivate::AppendLogToggleHintOnce(LogLine, bHinted, Settings, GET_MEMBER_NAME_CHECKED(UDazToUnrealSettings, LogUnlicensedPublisherAsWarning));
				UE_LOG(LogDazToUnreal, Warning, TEXT("%s"), *LogLine);
			}
			else
			{
				UE_LOG(LogDazToUnreal, Log, TEXT("%s"), *LogLine);
			}
		}
		UE_LOG(LogDazToUnreal, Log, TEXT("Provenance: '%s' - %d product(s) from %s, %d asset(s) stamped."), *AssetName, Provenance.Products.Num(), *Provenance.Source, StampedCount);

		if (Provenance.AnyUnlicensed())
		{
			if (!Settings->WarnOnUnlicensedPublisher)
			{
				return;
			}
			Message = FText::Format(LOCTEXT("UnlicensedProvenance", "{0}: a product is NOT from a licensed publisher.\n{1}\nCheck the read-me before shipping this asset."),
				FText::FromString(AssetName), FText::FromString(FString::Join(Lines, TEXT("\n"))));
			State = SNotificationItem::CS_None;
			ExpireSeconds = 20.0f;
		}
		else
		{
			Message = FText::Format(LOCTEXT("GoodProvenance", "{0}: provenance recorded on {1} asset(s).\n{2}"),
				FText::FromString(AssetName), FText::AsNumber(StampedCount), FText::FromString(FString::Join(Lines, TEXT("\n"))));
		}
	}

	FNotificationInfo Info(Message);
	Info.ExpireDuration = ExpireSeconds;
	Info.bFireAndForget = true;
	Info.bUseLargeFont = false;
	Info.bUseSuccessFailIcons = true;
	if (Provenance.HasProvenance() && !Provenance.Products[0].ReadMeUrl.IsEmpty())
	{
		const FString Url = Provenance.Products[0].ReadMeUrl;
		Info.Hyperlink = FSimpleDelegate::CreateLambda([Url]() { FPlatformProcess::LaunchURL(*Url, nullptr, nullptr); });
		Info.HyperlinkText = LOCTEXT("OpenReadMe", "Open the product read-me");
	}
	TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info);
	if (Item.IsValid())
	{
		Item->SetCompletionState(State);
	}
}

#undef LOCTEXT_NAMESPACE
