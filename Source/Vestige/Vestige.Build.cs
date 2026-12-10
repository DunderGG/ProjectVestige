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

		// Private: no other module uses our headers, so they don't need to expose these modules' types.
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

		// CQTest is a developer module, so it is only available to builds with developer tools (never shipping). Niagara is
		// there for the tests that read the saved farm action bursts; game code names no Niagara type.
		if (Target.bBuildDeveloperTools)
		{
			PrivateDependencyModuleNames.AddRange(new string[] {
				"CQTest",
				"Niagara"
			});
		}

		PublicIncludePaths.AddRange(new string[] {
			"Vestige"
		});
	}
}
