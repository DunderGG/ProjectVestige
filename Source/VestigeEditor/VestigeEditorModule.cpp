// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Core/VestigeSettingsLocal.h"
#include "Editor.h"
#include "Engine/UserInterfaceSettings.h"
#include "Modules/ModuleManager.h"
#include "VestigeEditorLog.h"

/** Applies the player's UI scale when Play in Editor begins, and restores the editor's when it ends. */
class FVestigeEditorModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		FEditorDelegates::BeginPIE.AddRaw(this, &FVestigeEditorModule::OnBeginPIE);
		FEditorDelegates::EndPIE.AddRaw(this, &FVestigeEditorModule::OnEndPIE);
	}

	virtual void ShutdownModule() override
	{
		FEditorDelegates::BeginPIE.RemoveAll(this);
		FEditorDelegates::EndPIE.RemoveAll(this);
		RestoreScale();
	}

private:
	void OnBeginPIE(bool)
	{
		if (!SavedScale.IsSet())
		{
			SavedScale = GetDefault<UUserInterfaceSettings>()->ApplicationScale;
		}

		if (UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get())
		{
			Settings->ApplyUIScale();
		}
		else
		{
			UE_LOG(LogVestigeEditor, Warning,
				TEXT("The engine's user settings aren't UVestigeSettingsLocal, so Play in Editor keeps the editor's UI scale. Check "
					 "GameUserSettingsClassName in DefaultEngine.ini."));
		}
	}

	void OnEndPIE(bool) { RestoreScale(); }

	void RestoreScale()
	{
		if (SavedScale.IsSet())
		{
			GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = SavedScale.GetValue();
			SavedScale.Reset();
		}
	}

	TOptional<float> SavedScale;
};

IMPLEMENT_MODULE(FVestigeEditorModule, VestigeEditor);
