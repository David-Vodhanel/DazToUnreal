// Copyright 2018-2019 David Vodhanel. All Rights Reserved.

using UnrealBuildTool;
using System.IO;
using System.Collections.Generic;

public class DazToUnreal : ModuleRules
{
	public DazToUnreal(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"Sockets",
				"Networking",
				"Json",
				// ... add other public dependencies that you statically link with here ...
			}
			);
			
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"AnimGraph",
				"BlueprintGraph",
				"Projects",
				"InputCore",
				"UnrealEd",
				"LevelEditor",
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore",
				"EditorScriptingUtilities",
				"SkeletalMeshUtilitiesCommon",
				"ControlRig",
				"ControlRigDeveloper",
				"ToolMenus",
				"ContentBrowser",
				"MaterialEditor",
				// ... add private dependencies that you statically link with here ...
			}
			);

#if UE_4_26_OR_LATER
		PrivateDependencyModuleNames.Add("DeveloperSettings");
#endif

#if UE_5_0_OR_LATER
		// UDynamicMesh appears in UFUNCTION signatures in DazToUnrealBlueprintUtils.h on every
		// engine version (the bodies are 5.8+ only), so UHT emits a GEOMETRYFRAMEWORK_API cross
		// module reference regardless - the dependency has to be declared for all UE5 builds.
		PrivateDependencyModuleNames.Add("GeometryCore");
		PrivateDependencyModuleNames.Add("GeometryFramework");
#endif

#if UE_5_1_OR_LATER
		PrivateDependencyModuleNames.Add("AlembicLibrary");
		PrivateDependencyModuleNames.Add("AlembicImporter");
		PrivateDependencyModuleNames.Add("MLDeformerFramework");
		PrivateDependencyModuleNames.Add("MLDeformerFrameworkEditor");
		PrivateDependencyModuleNames.Add("NeuralNetworkInference");
		PrivateDependencyModuleNames.Add("GeometryCache");
#endif

#if UE_5_2_OR_LATER
		PrivateDependencyModuleNames.Add("IKRig");
		PrivateDependencyModuleNames.Add("IKRigEditor");
#endif

#if UE_5_3_OR_LATER
		PrivateDependencyModuleNames.Remove("NeuralNetworkInference");
#endif

#if UE_5_4_OR_LATER
		PrivateDependencyModuleNames.Add("SkeletalMeshModifiers");
		PrivateDependencyModuleNames.Add("PhysicsUtilities");
#endif

#if UE_5_8_OR_LATER
		// Convert to MetaHuman: local body conform (MetaHumanCharacterEditor subsystem)
		// and Mutable reshape/fit/combine (bake-at-edit-time). New deps for this plugin.
		PrivateDependencyModuleNames.Add("MetaHumanCharacter");
		PrivateDependencyModuleNames.Add("MetaHumanCharacterEditor");
		PrivateDependencyModuleNames.Add("CustomizableObject");
		PrivateDependencyModuleNames.Add("CustomizableObjectEditor");
		PrivateDependencyModuleNames.Add("MutableTools");
		// Component template editing for MetaHuman character blueprint assembly
		PrivateDependencyModuleNames.Add("SubobjectDataInterface");
		// FImage pixel access for Daz skin-tone estimation
		PrivateDependencyModuleNames.Add("ImageCore");
		// Groom follicle mask generation (FGroomTextureBuilder) for scalp coverage under hair
		PrivateDependencyModuleNames.Add("HairStrandsCore");
		// Groom hair color: UMetaHumanInstance / FMetaHumanPaletteItemPath (instance parameter bags)
		PrivateDependencyModuleNames.Add("MetaHumanCharacterPalette");
#endif

		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
			);

        AddEngineThirdPartyPrivateStaticDependencies(Target, "FBX");
		AddEngineThirdPartyPrivateStaticDependencies(Target, new string[] { "MikkTSpace" });

		// Filter UE5 Content from UE4 builds
		string VersionSpecificFilterIni = Path.Combine(PluginDirectory, "Resources", "UE4_FilterPlugin.ini");
#if UE_5_0_OR_LATER
		VersionSpecificFilterIni = Path.Combine(PluginDirectory, "Resources", "UE5_FilterPlugin.ini");
#endif
#if UE_5_4_OR_LATER
		VersionSpecificFilterIni = Path.Combine(PluginDirectory, "Resources", "UE5_4_FilterPlugin.ini");
#endif
		string TargetFilterIni = Path.Combine(PluginDirectory, "Config", "FilterPlugin.ini");
		if (File.Exists(VersionSpecificFilterIni))
		{
			// Don't want to break builds if the path isn't writable
			try
			{
				Directory.CreateDirectory(Path.Combine(PluginDirectory, "Config"));
				File.Copy(VersionSpecificFilterIni, TargetFilterIni, true);
			}
			catch{}
		}

#if UE_5_4_OR_LATER
		// Plugins whose modules we statically link can't be optional, or the plugin will fail to load.
		// The engine only enables an optional plugin reference if the target receipt already built it,
		// so e.g. MetaHumanCharacter (EnabledByDefault false) is silently skipped in the launcher engine
		// and UnrealEditor-DazToUnreal.dll fails with missing imports.
		// The build only checks the descriptor. Per-engine templates in UnrealPlugin/Descriptors/ are
		// applied by Scripts/Set-EngineDescriptor.ps1.
		List<string> RequiredPlugins = new List<string> { "MLDeformerFramework", "NeuralMorphModel" };
#if UE_5_8_OR_LATER
		RequiredPlugins.AddRange(new string[] { "MetaHumanCharacter", "Mutable", "HairStrands" });
#endif
		string PluginFilePath = Path.Combine(PluginDirectory, "DazToUnreal.uplugin");
		PluginDescriptor Descriptor = PluginDescriptor.FromFile(EpicGames.Core.FileReference.FromString(PluginFilePath));
		List<string> NotRequired = new List<string>();
		foreach (string RequiredName in RequiredPlugins)
		{
			bool bIsRequired = false;
			if (Descriptor.Plugins != null)
			{
				foreach (PluginReferenceDescriptor Reference in Descriptor.Plugins)
				{
					if (string.Equals(Reference.Name, RequiredName, System.StringComparison.OrdinalIgnoreCase) && Reference.bEnabled && !Reference.bOptional)
					{
						bIsRequired = true;
						break;
					}
				}
			}
			if (!bIsRequired)
			{
				NotRequired.Add(RequiredName);
			}
		}
		if (NotRequired.Count > 0)
		{
			string EngineVersion = Target.Version.MajorVersion + "." + Target.Version.MinorVersion;
			throw new BuildException("DazToUnreal: " + PluginFilePath + " must reference these plugins as enabled and NOT optional for UE " + EngineVersion + ": " + string.Join(", ", NotRequired) +
				". Apply this engine's template, from the DazToUnreal repository root: pwsh -File Scripts/Set-EngineDescriptor.ps1 -EngineVersion " + EngineVersion);
		}
#endif
	}
}
