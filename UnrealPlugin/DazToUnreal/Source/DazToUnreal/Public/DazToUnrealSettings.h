#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/EngineTypes.h"
#include "UObject/SoftObjectPath.h"
#include "Misc/PackageName.h"
#include "DazToUnrealMaterialPack.h"
#include "DazToUnrealSettings.generated.h"

/**
* Settings for the DazToUnreal Plugin.
*/
UCLASS(config = Game, defaultconfig)
class DAZTOUNREAL_API UDazToUnrealSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDazToUnrealSettings(const FObjectInitializer& ObjectInitializer)
	{
		Port = 32345;
		ImportDirectory.Path = TEXT("/Game/DazToUnreal");
		AnimationImportDirectory.Path = TEXT("/Game/DazToUnreal/Animation");
		DeformerImportDirectory.Path = TEXT("/Game/DazToUnreal/MLDeformer");
		PoseImportDirectory.Path = TEXT("/Game/DazToUnreal/Pose");
		ShowFBXImportDialog = false;
		FrameZeroIsReferencePose = false;
		FixBoneRotationsOnImport = true;
		ZeroRootRotationOnImport = true;
		CombineIdenticalMaterials = true;
		UpdatedFbxAsAscii = false;
		CollapseBonesNotInTargetSkeleton = false;
		CollapseRigidPropBones = false;
		StampProvenanceMetadata = true;
		// The provenance alerts are off by default: a publisher name cannot show whether the per-asset licence a
		// game needs was bought, so they are not reliable yet. The Daz.* tags above still record everything.
		WarnOnMissingProvenance = false;
		WarnOnUnlicensedPublisher = false;
		LogMissingProvenanceAsError = false;
		LogUnlicensedPublisherAsWarning = false;
		// How the Daz content database names the publisher of a Daz-published product. The store's
		// own metadata is inconsistent about it, so all four spellings seen in the wild are listed.
		LicensedPublisherNames.Add(TEXT("Daz Originals"));
		LicensedPublisherNames.Add(TEXT("Daz Original"));
		LicensedPublisherNames.Add(TEXT("DAZ 3D"));
		LicensedPublisherNames.Add(TEXT("Daz 3D"));

		CreateAutoJCMControlRig = true;
		CreateFullBodyIKControlRig = true;

		Genesis1Skeleton = FSoftObjectPath(TEXT("/DazToUnreal/Genesis1BaseSkeleton.Genesis1BaseSkeleton"));
		Genesis3Skeleton = FSoftObjectPath(TEXT("/DazToUnreal/Genesis3BaseSkeleton.Genesis3BaseSkeleton"));
		Genesis8Skeleton = FSoftObjectPath(TEXT("/DazToUnreal/Genesis8BaseSkeleton.Genesis8BaseSkeleton"));
		OtherSkeletons.Add(TEXT("Genesis8_1Male"), FSoftObjectPath(TEXT("/DazToUnreal/Genesis8BaseSkeleton.Genesis8BaseSkeleton")));
		OtherSkeletons.Add(TEXT("Genesis8_1Female"), FSoftObjectPath(TEXT("/DazToUnreal/Genesis8BaseSkeleton.Genesis8BaseSkeleton")));

		AddIKBones = true;

		UseOriginalMaterialName = false;
		UseInternalMorphName = false;

		ArmsSubSurfaceOpacityGenesis1Texture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		FaceSubSurfaceOpacityGenesis1Texture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		LegsSubSurfaceOpacityGenesis1Texture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		TorsoSubSurfaceOpacityGenesis1Texture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));

		ArmsSubSurfaceOpacityGenesis3MaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		FaceSubSurfaceOpacityGenesis3MaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		LegsSubSurfaceOpacityGenesis3MaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		TorsoSubSurfaceOpacityGenesis3MaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));

		ArmsSubSurfaceOpacityGenesis3FemaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		FaceSubSurfaceOpacityGenesis3FemaleTexture = FSoftObjectPath(TEXT("/DazToUnreal/SSSTextures/Genesis3Female/FaceSSSTransparency.FaceSSSTransparency"));
		LegsSubSurfaceOpacityGenesis3FemaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		TorsoSubSurfaceOpacityGenesis3FemaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));

		ArmsSubSurfaceOpacityGenesis8MaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		FaceSubSurfaceOpacityGenesis8MaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		LegsSubSurfaceOpacityGenesis8MaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		TorsoSubSurfaceOpacityGenesis8MaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));

		ArmsSubSurfaceOpacityGenesis8FemaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		FaceSubSurfaceOpacityGenesis8FemaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		LegsSubSurfaceOpacityGenesis8FemaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		TorsoSubSurfaceOpacityGenesis8FemaleTexture = FSoftObjectPath(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));

		MaterialPropertyMapping.Add(TEXT("Specular Color"), TEXT("Glossy Specular"));
		MaterialPropertyMapping.Add(TEXT("Specular Strength"), TEXT("Glossy Layered Weight"));
		MaterialPropertyMapping.Add(TEXT("Specular Strength Texture"), TEXT("Glossy Layered Weight Texture"));
		MaterialPropertyMapping.Add(TEXT("Specular Strength Texture Active"), TEXT("Glossy Layered Weight Texture Active"));

		DefaultSkinDiffuseSubsurfaceColorWeight = 0.5f;
		DefaultEyeMoistureOpacity = 0.01f;
		DefaultCavityStrength = 0.5f;

		GeneratedMaterialsFolder.Path = TEXT("/Game/DazToUnreal/Common");

		CharacterTypeMapping.Add(TEXT("Genesis3Male"), TEXT("Genesis3"));
		CharacterTypeMapping.Add(TEXT("Genesis3Female"), TEXT("Genesis3"));
		CharacterTypeMapping.Add(TEXT("Genesis8Male"), TEXT("Genesis8"));
		CharacterTypeMapping.Add(TEXT("Genesis8Female"), TEXT("Genesis8"));
		CharacterTypeMapping.Add(TEXT("Genesis8_1Male"), TEXT("Genesis8"));
		CharacterTypeMapping.Add(TEXT("Genesis8_1Female"), TEXT("Genesis8"));
	}

	virtual FName GetCategoryName() const { return FName(TEXT("Plugins")); }

	/** The port that DazToUnreal will communicate on */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings, meta = (ConfigRestartRequired = true))
		int32 Port;

	/** Directory characters and props will be imported to */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings, meta = (RelativeToGameContentDir, LongPackageName))
		FDirectoryPath ImportDirectory;

	/** Directory animations will be imported to */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings, meta = (RelativeToGameContentDir, LongPackageName))
		FDirectoryPath AnimationImportDirectory;

	/** Directory animations will be imported to */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings, meta = (RelativeToGameContentDir, LongPackageName))
		FDirectoryPath DeformerImportDirectory;

	/** Directory PoseAssets will be imported to */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings, meta = (RelativeToGameContentDir, LongPackageName))
		FDirectoryPath PoseImportDirectory;

	/** Stamp every asset an import produces with Daz.* metadata tags (product name, store token, publisher, read-me URL) read from the DTU "Provenance" block, so the licence basis can always be found from the asset itself. */
	UPROPERTY(config, EditAnywhere, Category = Provenance)
		bool StampProvenanceMetadata;

	/** Show a red editor notification when a DTU arrives without a Provenance block. Off by default. The import still completes either way; the assets are tagged Daz.ProvenanceSource=MISSING. */
	UPROPERTY(config, EditAnywhere, Category = Provenance)
		bool WarnOnMissingProvenance;

	/** Show an editor notification when a product's publisher is not in Licensed Publisher Names. Off by default: a publisher name cannot show whether the per-asset licence a game needs was bought. Off: that import shows no notification; the Daz.* tags are stamped either way. */
	UPROPERTY(config, EditAnywhere, Category = Provenance)
		bool WarnOnUnlicensedPublisher;

	/** Publisher / artist names (as the Daz content database records them) whose products your Daz licence covers. A product from anyone else is always logged as "NOT a licensed publisher" at Log verbosity; it is raised as a Warning or a notification only when Log Unlicensed Publisher As Warning or Warn On Unlicensed Publisher is on (both off by default). */
	UPROPERTY(config, EditAnywhere, Category = Provenance)
		TArray<FString> LicensedPublisherNames;

	/** Write the "imported WITHOUT product provenance" line to the log as an Error. Off (the default): the same line is written at Log verbosity, so build systems that fail a step on any Error are not tripped. The notification is controlled separately by Warn On Missing Provenance. */
	UPROPERTY(config, EditAnywhere, Category = Provenance)
		bool LogMissingProvenanceAsError;

	/** Write the "NOT a licensed publisher" line (one per product whose publisher is not in Licensed Publisher Names) to the log as a Warning. Off (the default): the same line is written at Log verbosity, so build systems that fail a step on any Warning are not tripped. The notification is controlled separately by Warn On Unlicensed Publisher. */
	UPROPERTY(config, EditAnywhere, Category = Provenance)
		bool LogUnlicensedPublisherAsWarning;

	/** Show the FBX Import dialog when importing the udpated FBX file */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings, meta = (RelativeToGameContentDir, LongPackageName))
		bool ShowFBXImportDialog;

	/** Set the default pose for the character to match frame 0 */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings)
		bool FrameZeroIsReferencePose;

	/** Updates the bones to use a locale rotation.  This currently breaks animations coming from Daz Studio. */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings)
		bool FixBoneRotationsOnImport;

	/** Updates the bones to use a locale rotation.  This currently breaks animations coming from Daz Studio. */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings)
		bool ZeroRootRotationOnImport;

	/** Combines identical materials on import. Also combines the geometry sections. */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings)
		bool CombineIdenticalMaterials;

	/** If true write the Updated (intermediate) FBX file as Ascii */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings)
		bool UpdatedFbxAsAscii;

	/** Collapse bones that do not exist in the target skeleton on import, folding their skin
	    weights into the nearest surviving parent. Stops Daz prop bones (buttons, knots, ties)
	    accumulating on a shared skeleton. */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings)
		bool CollapseBonesNotInTargetSkeleton;

	/** Collapse rigid Daz prop bones (buttons, knots, ties) into their nearest surviving parent on
	    import. Unlike CollapseBonesNotInTargetSkeleton this needs no target skeleton and does no
	    name matching, so it is the one that works for Epic Skeleton / MetaHuman imports - those
	    force a unique skeleton, leaving nothing to compare names against. */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings)
		bool CollapseRigidPropBones;

	/** Bones to keep even when they would otherwise be collapsed. Applies to both collapse passes. */
	UPROPERTY(config, EditAnywhere, Category = PluginSettings, meta = (EditCondition = "CollapseBonesNotInTargetSkeleton || CollapseRigidPropBones"))
		TArray<FName> BonesToPreserveOnCollapse;

	/** Create a Control Rig based Post Process Animation for handling AutoJCM morphs */
	UPROPERTY(config, EditAnywhere, Category = ControlRig)
		bool CreateAutoJCMControlRig;

	/** Create a Full Body IK Control Rig for the character */
	UPROPERTY(config, EditAnywhere, Category = ControlRig)
		bool CreateFullBodyIKControlRig;

	/** Skeleton to use for Genesis 1 characters */
	UPROPERTY(config, EditAnywhere, Category = SkeletonSettings, meta = (AllowedClasses = "/Script/Engine.Skeleton"))
		FSoftObjectPath Genesis1Skeleton;

	/** Skeleton to use for Genesis 3 characters */
	UPROPERTY(config, EditAnywhere, Category = SkeletonSettings, meta = (AllowedClasses = "/Script/Engine.Skeleton"))
		FSoftObjectPath Genesis3Skeleton;

	/** Skeleton to use for Genesis 8 characters */
	UPROPERTY(config, EditAnywhere, Category = SkeletonSettings, meta = (AllowedClasses = "/Script/Engine.Skeleton"))
		FSoftObjectPath Genesis8Skeleton;

	/** Used to save the skeleton to use for other character types */
	UPROPERTY(config, EditAnywhere, Category = SkeletonSettings)
		TMap<FString, FSoftObjectPath> OtherSkeletons;

	/** Used to save the skeleton to use for other character types when twist bones are taken out of line */
	UPROPERTY(config, EditAnywhere, Category = SkeletonSettings)
		TMap<FString, FSoftObjectPath> SkeletonsWithTwistFix;

	/** A mapping of default post process animations for different skeletons */
	UPROPERTY(config, EditAnywhere, Category = SkeletonSettings)
		TMap<FSoftObjectPath, FSoftClassPath> SkeletonPostProcessAnimation;

	/** Used to make characters that are the same generation share a skeleton */
	UPROPERTY(config, EditAnywhere, Category = SkeletonSettings)
	TMap<FString, FString> CharacterTypeMapping;

	/** Add ik bones to the skeleton */
	UPROPERTY(config, EditAnywhere, Category = SkeletonSettings)
		bool AddIKBones;

	/** Target skeletal mesh to use when converting to Epic Skeleton. If not set, defaults to SKM_Quinn if present in the project. */
	UPROPERTY(config, EditAnywhere, Category = SkeletonSettings, meta = (AllowedClasses = "/Script/Engine.SkeletalMesh"))
		FSoftObjectPath EpicSkeletonMesh;

	/** Target MetaHuman body skeletal mesh used as the conform target when converting to MetaHuman. */
	UPROPERTY(config, EditAnywhere, Category = MetaHumanSettings, meta = (AllowedClasses = "/Script/Engine.SkeletalMesh"))
		FSoftObjectPath MetaHumanBodyMesh;

	/** Target skeleton the converted MetaHuman body is bound to. If not set, derived from MetaHumanBodyMesh. */
	UPROPERTY(config, EditAnywhere, Category = MetaHumanSettings, meta = (AllowedClasses = "/Script/Engine.Skeleton"))
		FSoftObjectPath MetaHumanTargetSkeleton;

	/** Actor blueprint template duplicated when assembling the converted MetaHuman character (needs components named Face and Body, like the MetaHuman pipeline templates). */
	UPROPERTY(config, EditAnywhere, Category = MetaHumanSettings, meta = (AllowedClasses = "/Script/Engine.Blueprint"))
		FSoftObjectPath MetaHumanActorTemplate = FSoftObjectPath(TEXT("/MetaHumanCharacter/BuildPipeline/BP_MetaHuman_Legacy.BP_MetaHuman_Legacy"));

	/** Opt-in: use Epic cloud auto-rigging for the face custom DNA. Requires an Epic account sign-in. The core body conversion never requires this. */
	UPROPERTY(config, EditAnywhere, Category = MetaHumanSettings)
		bool MetaHumanEnableCloudAutoRig = false;

	/** Opt-in: use Epic cloud texture synthesis for hi-res skin textures. Requires an Epic account sign-in. The core body conversion never requires this. */
	UPROPERTY(config, EditAnywhere, Category = MetaHumanSettings)
		bool MetaHumanEnableCloudTextureSynth = false;

	/** Material Packs to use.  Order matters, first matching material will be used.*/
	UPROPERTY(config, EditAnywhere, Category = MaterialSettings, meta = (AllowedClasses = "/Script/DazToUnreal.DazToUnrealMaterialPack"))
		TArray<FSoftObjectPath> MaterialPacks;

	/** Used to change the name of material parameters at import time */
	UPROPERTY(config, EditAnywhere, Category = MaterialSettings)
		TMap<FString, FString> MaterialPropertyMapping;

	/** Default Diffuse Subsurface Color Weight to use for Skin Materials */
	UPROPERTY(config, EditAnywhere, Category = MaterialSettings)
		float DefaultSkinDiffuseSubsurfaceColorWeight;

	/** Default Opacity to use for EyeMoisture, Tears, etc */
	UPROPERTY(config, EditAnywhere, Category = MaterialSettings)
		float DefaultEyeMoistureOpacity;

	/** Cavity darkening intensity for skin materials. Derived procedurally from the normal map Z channel.
	 *  0 = no cavity effect, 1 = full darkening in creases and pores. */
	UPROPERTY(config, EditAnywhere, Category = MaterialSettings, meta = (ClampMin = "0.0", ClampMax = "1.0"))
		float DefaultCavityStrength;

	/** Enable procedurally-generated base materials (BasePBRSkinMaterial, etc.).
	 *  When enabled, materials are built from C++ at editor startup and used in place
	 *  of the bundled plugin .uasset materials. Includes detail normal tiling,
	 *  cavity maps, and improved subsurface profile defaults. */
	UPROPERTY(config, EditAnywhere, Category = MaterialSettings, meta = (ConfigRestartRequired = true))
		bool bUseGeneratedBaseMaterials = false;

	/** Folder where procedurally-generated base materials are saved.
	 *  These are built from C++ at editor startup so they are always version-native.
	 *  Defaults to /Game/DazToUnreal/Common (project content directory). */
	UPROPERTY(config, EditAnywhere, Category = MaterialSettings, meta = (EditCondition = "bUseGeneratedBaseMaterials"))
		FDirectoryPath GeneratedMaterialsFolder;

	/** Returns the full FSoftObjectPath for a generated material if it exists on disk,
	 *  or a null path if it has not been built yet. */
	FSoftObjectPath GetGeneratedMaterialPath(const FString& AssetName) const
	{
		if (!bUseGeneratedBaseMaterials)
		{
			return FSoftObjectPath();
		}
		const FString& Folder = GeneratedMaterialsFolder.Path.IsEmpty()
			? FString(TEXT("/Game/DazToUnreal/Common"))
			: GeneratedMaterialsFolder.Path;
		const FString PackagePath = Folder / AssetName;
		if (FPackageName::DoesPackageExist(PackagePath))
		{
			return FSoftObjectPath(*(PackagePath + TEXT(".") + AssetName));
		}
		return FSoftObjectPath();
	}

	/** Use Original Name of Material */
	UPROPERTY(config, EditAnywhere, Category = MaterialSettings)
		bool UseOriginalMaterialName;

	/** Use the internal name rather than the display name when transfering morphs */
	UPROPERTY(config, EditAnywhere, Category = MorphSettings)
		bool UseInternalMorphName;

	/** Override for the sub surface scatter opacity texture for the arms and fingernails for Genesis 3 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath ArmsSubSurfaceOpacityGenesis1Texture;

	/** Override for the sub surface scatter opacity texture for the face, ears, and lips for Genesis 3 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath FaceSubSurfaceOpacityGenesis1Texture;

	/** Override for the sub surface scatter opacity texture for the legs and toenails for Genesis 3 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath LegsSubSurfaceOpacityGenesis1Texture;

	/** Override for the sub surface scatter opacity texture for the torso for Genesis 3 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath TorsoSubSurfaceOpacityGenesis1Texture;

	/** Override for the sub surface scatter opacity texture for the arms and fingernails for Genesis 3 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis3Male, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath ArmsSubSurfaceOpacityGenesis3MaleTexture;

	/** Override for the sub surface scatter opacity texture for the face, ears, and lips for Genesis 3 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis3Male, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath FaceSubSurfaceOpacityGenesis3MaleTexture;

	/** Override for the sub surface scatter opacity texture for the legs and toenails for Genesis 3 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis3Male, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath LegsSubSurfaceOpacityGenesis3MaleTexture;

	/** Override for the sub surface scatter opacity texture for the torso for Genesis 3 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis3Male, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath TorsoSubSurfaceOpacityGenesis3MaleTexture;

	/** Override for the sub surface scatter opacity texture for the arms and fingernails for Genesis 3 Female  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis3Female, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath ArmsSubSurfaceOpacityGenesis3FemaleTexture;

	/** Override for the sub surface scatter opacity texture for the face, ears, and lips for Genesis 3 Female  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis3Female, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath FaceSubSurfaceOpacityGenesis3FemaleTexture;

	/** Override for the sub surface scatter opacity texture for the legs and toenails for Genesis 3 Female  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis3Female, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath LegsSubSurfaceOpacityGenesis3FemaleTexture;

	/** Override for the sub surface scatter opacity texture for the torso for Genesis 3 Female  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis3Female, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath TorsoSubSurfaceOpacityGenesis3FemaleTexture;

	/** Override for the sub surface scatter opacity texture for the arms and fingernails for Genesis 8 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis8Male, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath ArmsSubSurfaceOpacityGenesis8MaleTexture;

	/** Override for the sub surface scatter opacity texture for the face, ears, and lips for Genesis 8 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis8Male, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath FaceSubSurfaceOpacityGenesis8MaleTexture;

	/** Override for the sub surface scatter opacity texture for the legs and toenails for Genesis 8 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis8Male, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath LegsSubSurfaceOpacityGenesis8MaleTexture;

	/** Override for the sub surface scatter opacity texture for the torso for Genesis 8 Male  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis8Male, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath TorsoSubSurfaceOpacityGenesis8MaleTexture;

	/** Override for the sub surface scatter opacity texture for the arms and fingernails for Genesis 8 Female  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis8Female, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath ArmsSubSurfaceOpacityGenesis8FemaleTexture;

	/** Override for the sub surface scatter opacity texture for the face, ears, and lips for Genesis 8 Female  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis8Female, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath FaceSubSurfaceOpacityGenesis8FemaleTexture;

	/** Override for the sub surface scatter opacity texture for the legs and toenails for Genesis 8 Female  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis8Female, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath LegsSubSurfaceOpacityGenesis8FemaleTexture;

	/** Override for the sub surface scatter opacity texture for the torso for Genesis 8 Female  */
	UPROPERTY(config, EditAnywhere, Category = SubSurfaceScatterGenesis8Female, meta = (AllowedClasses = "/Script/Engine.Texture"))
		FSoftObjectPath TorsoSubSurfaceOpacityGenesis8FemaleTexture;


	FSoftObjectPath FindMaterial(FString ShaderName, EDazMaterialType MaterialType) const
	{
		for (FSoftObjectPath MaterialPackPath : MaterialPacks)
		{
			if (UDazToUnrealMaterialPack* MaterialPack = Cast<UDazToUnrealMaterialPack>(MaterialPackPath.TryLoad()))
			{
				FSoftObjectPath MaterialPath = MaterialPack->FindMaterial(ShaderName, MaterialType);
				if (MaterialPath.IsValid() && !MaterialPath.IsNull())
				{
					return MaterialPath;
				}
			}
		}

		// Hard code the old settings.  This could be done via a built in pack instead, but would need to be made in 4.25.
		if (MaterialType == EDazMaterialType::Base)
		{
			if (ShaderName.Compare(TEXT("Daz Studio Default")) == 0) return FSoftObjectPath(TEXT("/DazToUnreal/DSDBaseMaterial.DSDBaseMaterial"));
			if (ShaderName.Compare(TEXT("omUberSurface")) == 0) return FSoftObjectPath(TEXT("/DazToUnreal/omUberBaseMaterial.omUberBaseMaterial"));
			if (ShaderName.Compare(TEXT("AoA_Subsurface")) == 0) return FSoftObjectPath(TEXT("/DazToUnreal/AoASubsurfaceBaseMaterial.AoASubsurfaceBaseMaterial"));
			if (ShaderName.Compare(TEXT("Iray Uber")) == 0)
			{
				return FSoftObjectPath(TEXT("/DazToUnreal/IrayUberBaseMaterial.IrayUberBaseMaterial"));
			}
			if (ShaderName.Compare(TEXT("PBRSkin")) == 0)
			{
				return FSoftObjectPath(TEXT("/DazToUnreal/BasePBRSkinMaterial.BasePBRSkinMaterial"));
			}
		}

		if (MaterialType == EDazMaterialType::Skin)
		{
			if (ShaderName.Compare(TEXT("Daz Studio Default")) == 0) return FSoftObjectPath(TEXT("/DazToUnreal/DSDBaseMaterial.DSDBaseMaterial"));
			if (ShaderName.Compare(TEXT("omUberSurface")) == 0) return FSoftObjectPath(TEXT("/DazToUnreal/omUberSkinMaterial.omUberSkinMaterial"));
			if (ShaderName.Compare(TEXT("AoA_Subsurface")) == 0) return FSoftObjectPath(TEXT("/DazToUnreal/AoASubsurfaceSkinMaterial.AoASubsurfaceSkinMaterial"));
			if (ShaderName.Compare(TEXT("Iray Uber")) == 0)
			{
				FSoftObjectPath Generated = GetGeneratedMaterialPath(TEXT("BaseIrayUberSkinMaterial"));
				if (!Generated.IsNull()) return Generated;
				return FSoftObjectPath(TEXT("/DazToUnreal/IrayUberSkinMaterial.IrayUberSkinMaterial"));
			}
			if (ShaderName.Compare(TEXT("PBRSkin")) == 0)
			{
				FSoftObjectPath Generated = GetGeneratedMaterialPath(TEXT("BasePBRSkinMaterial"));
				if (!Generated.IsNull()) return Generated;
				return FSoftObjectPath(TEXT("/DazToUnreal/BasePBRSkinMaterial.BasePBRSkinMaterial"));
			}
		}

		if (MaterialType == EDazMaterialType::Base) return FSoftObjectPath(TEXT("/DazToUnreal/BaseMaterial.BaseMaterial"));
		if (MaterialType == EDazMaterialType::Alpha) return FSoftObjectPath(TEXT("/DazToUnreal/BaseAlphaMaterial.BaseAlphaMaterial"));
		if (MaterialType == EDazMaterialType::Masked) return FSoftObjectPath(TEXT("/DazToUnreal/BaseMaskedMaterial.BaseMaskedMaterial"));
		if (MaterialType == EDazMaterialType::Skin) return FSoftObjectPath(TEXT("/DazToUnreal/BaseSSSSkinMaterial.BaseSSSSkinMaterial"));
		if (MaterialType == EDazMaterialType::Hair) return FSoftObjectPath(TEXT("/DazToUnreal/BaseHairMaterial.BaseHairMaterial"));
		if (MaterialType == EDazMaterialType::Scalp) return FSoftObjectPath(TEXT("/DazToUnreal/BaseScalpMaterial.BaseScalpMaterial"));
		if (MaterialType == EDazMaterialType::EyeMoisture) return FSoftObjectPath(TEXT("/DazToUnreal/BaseAlphaMaterial.BaseAlphaMaterial"));
		if (MaterialType == EDazMaterialType::Cornea) return FSoftObjectPath(TEXT("/DazToUnreal/BaseAlphaMaterial.BaseAlphaMaterial"));
		if (MaterialType == EDazMaterialType::NoDraw) return FSoftObjectPath(TEXT("/DazToUnreal/NoDrawMaterial.NoDrawMaterial"));
		if (MaterialType == EDazMaterialType::Eyes) return FSoftObjectPath(TEXT("/DazToUnreal/BasePBRSkinMaterial.BasePBRSkinMaterial"));

		// Fall back to a known default if nothing else was found.
		return FSoftObjectPath(TEXT("/DazToUnreal/BaseMaterial.BaseMaterial"));
	}
};