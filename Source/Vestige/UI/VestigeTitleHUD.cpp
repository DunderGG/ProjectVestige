// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTitleHUD.h"

#include "Core/VestigeLog.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/NavigationConfig.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Save/VestigeSaveSubsystem.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeNavigationConfig.h"
#include "UI/VestigeTitleSceneWidget.h"
#include "UI/VestigeTitleWidget.h"

#define LOCTEXT_NAMESPACE "VestigeTitleHUD"

namespace VestigeTitleScreen
{
	// The order on the player's screen. Never below 0: Slate's overlay reads -1 as "add on top".
	constexpr int32 SceneZOrder = 0;
	constexpr int32 LayoutZOrder = 1;
}

AVestigeTitleHUD::AVestigeTitleHUD()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AVestigeTitleHUD::BeginPlay()
{
	Super::BeginPlay();
	ULocalPlayer* LocalPlayer = PlayerOwner ? PlayerOwner->GetLocalPlayer() : nullptr;
	if (!LocalPlayer || !GetWorld() || !GetWorld()->GetGameViewport())
	{
		return;
	}
	UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(GetWorld());
	if (!Saves || !LayoutWidgetClass || !TitleWidgetClass || FarmMap.IsNull())
	{
		VESTIGE_LOG(this, LogVestige, Error, "The title needs a save subsystem, layout, title widget and farm map.");
		return;
	}

	ShowScene();
	Layout = CreateWidget<UVestigeLayoutWidget>(PlayerOwner, LayoutWidgetClass);
	if (!Layout || !Layout->AddToPlayerScreen(VestigeTitleScreen::LayoutZOrder))
	{
		VESTIGE_LOG(this, LogVestige, Error, "Could not show the title layout.");
		return;
	}
	if (FSlateApplication::IsInitialized())
	{
		if (const TSharedPtr<FSlateUser> SlateUser = LocalPlayer->GetSlateUser())
		{
			NavigationConfig = VestigeUI::MakeNavigationConfig();
			NavigationUser = SlateUser;
			SlateUser->SetUserNavigationConfig(NavigationConfig);
		}
#if WITH_EDITOR
		if (GIsEditor)
		{
			constexpr int32 PrimaryUserIndex = 0;
			FSlateApplication::Get().SetUserFocusToGameViewport(PrimaryUserIndex);
		}
#endif
	}
	Title = Layout->PushToLayer(EVestigeUILayer::Menu, TitleWidgetClass,
		[this, Saves](UVestigeTitleWidget& Screen)
		{
			Screen.OnStartRequested.BindUObject(this, &AVestigeTitleHUD::RequestStart);
			Screen.OnQuitRequested.BindUObject(this, &AVestigeTitleHUD::RequestQuit);
			Screen.ShowChoices(Saves->ProbeTitleSave().Outcome);
		});
	if (GEngine)
	{
		GEngine->OnTravelFailure().AddUObject(this, &AVestigeTitleHUD::HandleTravelFailure);
	}
}

void AVestigeTitleHUD::ShowScene()
{
	Scene = SceneWidgetClass ? CreateWidget<UVestigeTitleSceneWidget>(PlayerOwner, SceneWidgetClass) : nullptr;
	if (!Scene || !Scene->AddToPlayerScreen(VestigeTitleScreen::SceneZOrder))
	{
		VESTIGE_LOG(
			this, LogVestige, Error, "Could not show the title's picture. Is Scene Widget Class set on {Class}?", GetClass()->GetName());
		Scene = nullptr;
	}
}

void AVestigeTitleHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GEngine)
	{
		GEngine->OnTravelFailure().RemoveAll(this);
	}
	if (const TSharedPtr<FSlateUser> SlateUser = NavigationUser.Pin())
	{
		if (SlateUser->GetUserNavigationConfig() == NavigationConfig)
		{
			SlateUser->SetUserNavigationConfig(nullptr);
		}
	}
	if (Layout)
	{
		Layout->RemoveFromParent();
		Layout = nullptr;
		Title = nullptr;
	}
	if (Scene)
	{
		Scene->RemoveFromParent();
		Scene = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AVestigeTitleHUD::RequestStart(EVestigeTitleChoice Choice)
{
	if (bLeaving)
	{
		return;
	}
	bLeaving = true;
	UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(GetWorld());
	if (!Saves || !Saves->StartFromTitle(FarmMap.ToSoftObjectPath().GetLongPackageFName(), Choice))
	{
		ShowFailure();
	}
}

void AVestigeTitleHUD::HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& Error)
{
	if (bLeaving && World == GetWorld())
	{
		ShowFailure();
	}
}

void AVestigeTitleHUD::ShowFailure()
{
	bLeaving = false;
	const UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(GetWorld());
	if (Title && Saves)
	{
		Title->ShowChoices(Saves->ProbeTitleSave().Outcome, LOCTEXT("Failure", "Could not start the farm. Please try again."));
	}
}

void AVestigeTitleHUD::RequestQuit()
{
	if (!bLeaving && PlayerOwner)
	{
		bLeaving = true;
		UKismetSystemLibrary::QuitGame(this, PlayerOwner, EQuitPreference::Quit, false);
	}
}

#undef LOCTEXT_NAMESPACE
