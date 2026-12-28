// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "VestigeTuneNameWidget.generated.h"

class UTextBlock;
class UVestigeTuneData;
class UVestigeTuneSubsystem;

/**
 * The name of the tune that just started: the base of WBP_TuneName (Content/Vestige/UI), placed in the top right corner of WBP_Hud
 * (Systems.md, section 6, the tune's name). It listens to UVestigeTuneSubsystem itself and owns the wait, the fades and when to skip
 * a name; the subsystem remembers which names were shown. Each name shows once until the game is closed. It takes no input. It ticks
 * only while a name shows: Slate ticks only what it paints, and a hidden name is collapsed.
 */
UCLASS(Abstract)
class UVestigeTuneNameWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UVestigeTuneNameWidget(const FObjectInitializer& ObjectInitializer);

	/**
	 * Whether a talk or a screen is open. A name that comes up meanwhile is skipped, and one already showing goes at once. Unless it
	 * was fully visible first, its tune shows it again the next time it plays.
	 */
	void SetScreenOpen(bool bInScreenOpen);

	/**
	 * Sets the name's opacity for the world time Now, counts it as shown once it is fully visible and collapses it at the end. Called
	 * every frame while a name shows; public so tests need no Slate.
	 */
	void UpdateOpacity(double Now);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Waits to show StartedTune's name, unless it was shown before. It replaces a name that waits or shows. */
	void AwaitName(const UVestigeTuneData& StartedTune);

	/** Shows the waiting name, or skips it when the player couldn't see it or can't hear the music. */
	void ShowName();

	/** Lets go of the name, waiting or shown, and collapses. */
	void DropName();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	/** Seconds from the tune's start until its name fades in. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = "0", Units = "s"))
	float ShowDelaySeconds = 2.f;

	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = "0", Units = "s"))
	float FadeInSeconds = 0.6f;

	/** Seconds the name stays fully visible. */
	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = "0", Units = "s"))
	float HoldSeconds = 4.f;

	UPROPERTY(EditDefaultsOnly, Category = "Style", meta = (AllowPrivateAccess = "true", ClampMin = "0", Units = "s"))
	float FadeOutSeconds = 1.2f;

	TWeakObjectPtr<UVestigeTuneSubsystem> Tunes;

	/** The tune whose name waits or fades in, until the name counts as shown. Weak: the tune belongs to the map that plays it. */
	TWeakObjectPtr<const UVestigeTuneData> Tune;

	FTimerHandle ShowTimer;

	/** World time, in seconds, when the name that shows appeared. */
	double ShownTime = 0.0;

	bool bNameShown = false;
	bool bScreenOpen = false;
};
