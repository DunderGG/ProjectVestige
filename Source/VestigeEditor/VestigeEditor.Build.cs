// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

using UnrealBuildTool;

/** The editor-only module: tools that make content the editor's Python can't reach. Never part of a game build. */
public class VestigeEditor : ModuleRules
{
	public VestigeEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// No other module uses our headers, so everything is private. Vestige is here for
		// the settings the module applies in Play in Editor.
		PrivateDependencyModuleNames.AddRange(new string[] {
			"AssetRegistry",
			"Core",
			"CoreUObject",
			"Engine",
			"Json",
			"JsonUtilities",
			"Landscape",
			"MovieScene",
			"MovieSceneTracks",
			"Niagara",
			"NiagaraCore",
			"NiagaraEditor",
			"UMG",
			"UMGEditor",
			"UnrealEd",
			"Vestige"
		});

		PrivateIncludePaths.AddRange(new string[] {
			"VestigeEditor"
		});
	}
}
