// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/HUD.h"
#include "Misc/Optional.h"
#include "Templates/SubclassOf.h"
#include "VestigeTitleHUD.generated.h"

class FNavigationConfig;
class FSlateUser;
class UGameViewportClient;
class UVestigeLayoutWidget;
class UVestigeSettingsWidget;
class UVestigeTitleMusicComponent;
class UVestigeTitleSceneWidget;
class UVestigeTitleWidget;
enum class EVestigeTitleChoice : uint8;

/** Hosts only the title menu, the picture behind it and its music. The farm's HUD and player classes are not needed until travel. */
UCLASS()
class AVestigeTitleHUD : public AHUD
{
	GENERATED_BODY()

public:
	AVestigeTitleHUD();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Shows the picture behind the menu. The menu works without it, so a failure is only logged. */
	void ShowScene();

	/** Skips drawing the title map's empty world, which the picture covers. The viewport still clears itself each frame. */
	void StopDrawingWorld();
	void ResumeDrawingWorld();

	/** Reads the saves and gives Screen its choices, with Error if a start has just failed. */
	void OfferChoices(UVestigeTitleWidget& Screen, const FText& Error = FText::GetEmpty()) const;

	/** The date Continue opens as the farm's HUD writes it, or empty when the save doesn't say. */
	FText DescribeSavedMorning(const TOptional<int32>& SavedDay) const;

	void ShowSettings();

	/**
	 * Accepts the choice, shows that the farm is loading and fades the theme out. The start itself is submitted once the theme has
	 * faded, or a tick later without one, so the message is drawn first.
	 */
	void RequestStart(EVestigeTitleChoice Choice);
	void SubmitStart(EVestigeTitleChoice Choice);
	void RequestQuit();
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& Error);
	void ShowFailure();

	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeLayoutWidget> LayoutWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeTitleWidget> TitleWidgetClass;

	/** The picture behind the menu (WBP_TitleScene). */
	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeTitleSceneWidget> SceneWidgetClass;

	/** The farm's settings screen (WBP_Settings). */
	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeSettingsWidget> SettingsWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (AllowPrivateAccess = "true"))
	TSoftObjectPtr<UWorld> FarmMap;

	/** The title's theme, from the title's start until the farm opens. */
	UPROPERTY(VisibleAnywhere, Category = "Title", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UVestigeTitleMusicComponent> Music;

	UPROPERTY(Transient)
	TObjectPtr<UVestigeLayoutWidget> Layout;

	UPROPERTY(Transient)
	TObjectPtr<UVestigeTitleWidget> Title;

	/** Outside the layout, whose menu layer draws only its top screen, so the picture stays while another screen covers the title. */
	UPROPERTY(Transient)
	TObjectPtr<UVestigeTitleSceneWidget> Scene;

	TSharedPtr<FNavigationConfig> NavigationConfig;
	TWeakPtr<FSlateUser> NavigationUser;

	/** The settings screen last pushed. The menu stack owns it. */
	TWeakObjectPtr<UVestigeSettingsWidget> SettingsScreen;

	/** The viewport this HUD stopped drawing the world of, to restore. It outlives the title's map. */
	TWeakObjectPtr<UGameViewportClient> ViewportWithoutWorld;

	/** The accepted start waiting for the theme to fade, or for its tick. */
	FTimerHandle StartTimer;
	bool bLeaving = false;
};
