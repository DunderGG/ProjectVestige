// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Modules/ModuleManager.h"
#include "Editor.h"
#include "Engine/UserInterfaceSettings.h"

/** Restore the editor's UI scale after play, including sessions that never create a game HUD. */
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
