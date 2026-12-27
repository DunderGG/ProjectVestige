// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTitleHUD.h"

#include "Audio/VestigeTitleMusicComponent.h"
#include "Core/VestigeLog.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/NavigationConfig.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Save/VestigeSaveSubsystem.h"
#include "Time/VestigeClockSubsystem.h"
#include "TimerManager.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeMenuWidget.h"
#include "UI/VestigeNavigationConfig.h"
#include "UI/VestigeSettingsWidget.h"
#include "UI/VestigeTitleSceneWidget.h"
#include "UI/VestigeTitleWidget.h"

#define LOCTEXT_NAMESPACE "VestigeTitleHUD"

namespace VestigeTitleScreen
{
	// The order on the player's screen. Never below 0: Slate's overlay reads -1 as "add on top".
	constexpr int32 SceneZOrder = 0;
	constexpr int32 LayoutZOrder = 1;

	// Opening a map stops every sound and blocks the game thread that runs fades, so the fade ends a little before travel,
	// VestigeUI::LeaveDelaySeconds after it starts.
	constexpr float ThemeFadeOutSeconds = 0.2f;
}

AVestigeTitleHUD::AVestigeTitleHUD()
{
	PrimaryActorTick.bCanEverTick = false;
	Music = CreateDefaultSubobject<UVestigeTitleMusicComponent>(TEXT("Music"));
}

void AVestigeTitleHUD::BeginPlay()
{
	Super::BeginPlay();
	ULocalPlayer* LocalPlayer = PlayerOwner ? PlayerOwner->GetLocalPlayer() : nullptr;
	if (!LocalPlayer || !GetWorld() || !GetWorld()->GetGameViewport())
	{
		return;
	}
	if (!UVestigeSaveSubsystem::Get(GetWorld()) || !LayoutWidgetClass || !TitleWidgetClass || FarmMap.IsNull())
	{
		VESTIGE_LOG(this, LogVestige, Error, "The title needs a save subsystem, layout, title widget and farm map.");
		return;
	}

	if (!SettingsWidgetClass)
	{
		VESTIGE_LOG(
			this, LogVestige, Error, "No Settings Widget Class is set on {Class}, so Settings does nothing.", GetClass()->GetName());
	}

	ShowScene();
	Layout = CreateWidget<UVestigeLayoutWidget>(PlayerOwner, LayoutWidgetClass);
	if (!Layout || !Layout->AddToPlayerScreen(VestigeTitleScreen::LayoutZOrder))
	{
		VESTIGE_LOG(this, LogVestige, Error, "Could not show the title layout.");
		return;
	}
	StopDrawingWorld();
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
		[this](UVestigeTitleWidget& Screen)
		{
			Screen.OnStartRequested.BindUObject(this, &AVestigeTitleHUD::RequestStart);
			Screen.OnSettingsRequested.BindUObject(this, &AVestigeTitleHUD::ShowSettings);
			Screen.OnQuitRequested.BindUObject(this, &AVestigeTitleHUD::RequestQuit);
			OfferChoices(Screen);
		});
	if (GEngine)
	{
		GEngine->OnTravelFailure().AddUObject(this, &AVestigeTitleHUD::HandleTravelFailure);
	}
	Music->Play();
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

void AVestigeTitleHUD::StopDrawingWorld()
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Viewport && !Viewport->bDisableWorldRendering)
	{
		Viewport->bDisableWorldRendering = true;
		ViewportWithoutWorld = Viewport;
	}
}

void AVestigeTitleHUD::ResumeDrawingWorld()
{
	if (UGameViewportClient* Viewport = ViewportWithoutWorld.Get())
	{
		Viewport->bDisableWorldRendering = false;
	}
	ViewportWithoutWorld.Reset();
}

void AVestigeTitleHUD::OfferChoices(UVestigeTitleWidget& Screen, const FText& Error) const
{
	if (const UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(GetWorld()))
	{
		const FVestigeTitleSave Saved = Saves->ProbeTitleSave();
		Screen.ShowChoices(Saved.Outcome, DescribeSavedMorning(Saved.SavedDay), Error);
	}
}

FText AVestigeTitleHUD::DescribeSavedMorning(const TOptional<int32>& SavedDay) const
{
	const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(GetWorld());
	if (!Clock || !SavedDay)
	{
		return FText::GetEmpty();
	}
	const FVestigeCalendar& Calendar = Clock->GetCalendar();
	const FVestigeDate Date = Calendar.GetDate(*SavedDay);
	return AVestigeHUD::FormatDate(Date, Calendar.GetSeasonName(Date));
}

void AVestigeTitleHUD::ShowSettings()
{
	const UVestigeSettingsWidget* OpenSettings = SettingsScreen.Get();
	if (bLeaving || !Layout || !SettingsWidgetClass || (OpenSettings && OpenSettings->IsActivated()))
	{
		return;
	}
	SettingsScreen = Layout->PushToLayer(EVestigeUILayer::Menu, SettingsWidgetClass);
}

void AVestigeTitleHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(StartTimer);
	ResumeDrawingWorld();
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
	if (Title)
	{
		Title->ShowLoading();
	}
	const FTimerDelegate Submit = FTimerDelegate::CreateUObject(this, &AVestigeTitleHUD::SubmitStart, Choice);
	if (Music->FadeOut(VestigeTitleScreen::ThemeFadeOutSeconds))
	{
		// The HUD's own timer, never a callback from the sound, so a sound can't keep the farm from opening.
		constexpr bool bLoop = false;
		GetWorldTimerManager().SetTimer(StartTimer, Submit, VestigeUI::LeaveDelaySeconds, bLoop);
		return;
	}
	// Travel runs before Slate draws, so submitting now would never show that the farm is loading.
	StartTimer = GetWorldTimerManager().SetTimerForNextTick(Submit);
}

void AVestigeTitleHUD::SubmitStart(EVestigeTitleChoice Choice)
{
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
	// Travel can fail for another reason while the accepted start waits.
	GetWorldTimerManager().ClearTimer(StartTimer);
	Music->Play();
	if (Title)
	{
		OfferChoices(*Title, LOCTEXT("Failure", "Could not start the farm. Please try again."));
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
