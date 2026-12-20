// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Vestige : ModuleRules
{
	public Vestige(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayTags"
		});

		// Private: the one module that uses our headers, VestigeEditor, needs none of these modules' types, so they aren't exposed.
		PrivateDependencyModuleNames.AddRange(new string[] {
			"AIModule",
			"AssetRegistry",
			"AudioModulation",
			"CommonInput",
			"CommonUI",
			"Slate",
			"DeveloperSettings",
			"EngineSettings",
			"GameplayAbilities",
			"GameplayTasks",
			"SlateCore",
			"UMG"
		});

		// CQTest is a developer module, so it is only available to builds with developer tools (never shipping). Niagara and
		// Landscape are there for the tests that read the saved farm action bursts and the farm's Landscape; game code names
		// neither a Niagara nor a Landscape type.
		if (Target.bBuildDeveloperTools)
		{
			PrivateDependencyModuleNames.AddRange(new string[] {
				"CQTest",
				"Landscape",
				"Niagara"
			});
		}

		PublicIncludePaths.AddRange(new string[] {
			"Vestige"
		});
	}
}
