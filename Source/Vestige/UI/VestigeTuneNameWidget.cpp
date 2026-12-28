// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeTuneNameWidget.h"

#include "Audio/VestigeTuneData.h"
#include "Audio/VestigeTuneSubsystem.h"
#include "Components/TextBlock.h"
#include "Core/VestigeSettingsLocal.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UI/VestigeFade.h"

namespace VestigeTuneName
{
	/** False when the player has turned the music off: a name for music nobody hears is noise. */
	bool IsMusicAudible()
	{
		const UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
		return !Settings
			|| (Settings->GetVolumePercent(EVestigeVolumeCategory::Music) > VestigeVolume::MinPercent
				&& Settings->GetVolumePercent(EVestigeVolumeCategory::Master) > VestigeVolume::MinPercent);
	}
}

UVestigeTuneNameWidget::UVestigeTuneNameWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// Hidden until a tune starts. Internal, as the HUD widget's constructor does, so no visibility event fires on the default object.
	SetVisibilityInternal(ESlateVisibility::Collapsed);
}

void UVestigeTuneNameWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UVestigeTuneSubsystem* TuneSubsystem = UVestigeTuneSubsystem::Get(GetWorld()))
	{
		TuneSubsystem->OnTuneStarted.AddUObject(this, &UVestigeTuneNameWidget::AwaitName);
		Tunes = TuneSubsystem;
	}
}

void UVestigeTuneNameWidget::NativeDestruct()
{
	if (UVestigeTuneSubsystem* TuneSubsystem = Tunes.Get())
	{
		TuneSubsystem->OnTuneStarted.RemoveAll(this);
	}
	Tunes.Reset();
	DropName();
	Super::NativeDestruct();
}

void UVestigeTuneNameWidget::AwaitName(const UVestigeTuneData& StartedTune)
{
	DropName();
	const UVestigeTuneSubsystem* TuneSubsystem = Tunes.Get();
	const UWorld* World = GetWorld();
	if (!TuneSubsystem || !World || TuneSubsystem->WasNameShown(StartedTune) || StartedTune.GetTuneName().IsEmpty())
	{
		return;
	}

	Tune = &StartedTune;
	// A delay of 0 would clear the timer instead of setting it.
	const float DelaySeconds = FMath::Max(ShowDelaySeconds, UE_KINDA_SMALL_NUMBER);
	World->GetTimerManager().SetTimer(ShowTimer, this, &UVestigeTuneNameWidget::ShowName, DelaySeconds, false);
}

void UVestigeTuneNameWidget::ShowName()
{
	const UVestigeTuneData* WaitingTune = Tune.Get();
	const UWorld* World = GetWorld();
	if (!WaitingTune || !World || bScreenOpen || !VestigeTuneName::IsMusicAudible())
	{
		DropName();
		return;
	}

	NameText->SetText(WaitingTune->GetTuneName());
	bNameShown = true;
	ShownTime = World->GetTimeSeconds();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	UpdateOpacity(ShownTime);
}

void UVestigeTuneNameWidget::SetScreenOpen(bool bInScreenOpen)
{
	bScreenOpen = bInScreenOpen;
	// A name that still waits stays: the screen may be closed again before its time comes.
	if (bScreenOpen && bNameShown)
	{
		DropName();
	}
}

void UVestigeTuneNameWidget::UpdateOpacity(double Now)
{
	if (!bNameShown)
	{
		return;
	}

	const double Age = Now - ShownTime;
	const double Lifetime = FadeInSeconds + HoldSeconds + FadeOutSeconds;
	SetRenderOpacity(VestigeUI::GetFadeOpacity(Age, Lifetime, FadeInSeconds, FadeOutSeconds));

	if (Age >= FadeInSeconds)
	{
		const UVestigeTuneData* ShownTune = Tune.Get();
		UVestigeTuneSubsystem* TuneSubsystem = Tunes.Get();
		if (ShownTune && TuneSubsystem)
		{
			TuneSubsystem->MarkNameShown(*ShownTune);
		}
		// Let go of, so it is marked once.
		Tune.Reset();
	}
	if (Age >= Lifetime)
	{
		DropName();
	}
}

void UVestigeTuneNameWidget::DropName()
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ShowTimer);
	}
	Tune.Reset();
	bNameShown = false;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UVestigeTuneNameWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// The fade follows the world's clock, so it pauses with the game, as the messages' fade does.
	if (const UWorld* World = GetWorld())
	{
		UpdateOpacity(World->GetTimeSeconds());
	}
}
