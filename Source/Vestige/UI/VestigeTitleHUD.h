// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "GameFramework/HUD.h"
#include "Templates/SubclassOf.h"
#include "VestigeTitleHUD.generated.h"

class FNavigationConfig;
class FSlateUser;
class UVestigeLayoutWidget;
class UVestigeTitleSceneWidget;
class UVestigeTitleWidget;
enum class EVestigeTitleChoice : uint8;

/** Hosts only the title menu and the picture behind it. The farm's HUD and player classes are not needed until travel. */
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

	void RequestStart(EVestigeTitleChoice Choice);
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

	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (AllowPrivateAccess = "true"))
	TSoftObjectPtr<UWorld> FarmMap;

	UPROPERTY(Transient)
	TObjectPtr<UVestigeLayoutWidget> Layout;

	UPROPERTY(Transient)
	TObjectPtr<UVestigeTitleWidget> Title;

	/** Outside the layout, whose menu layer draws only its top screen, so the picture stays while another screen covers the title. */
	UPROPERTY(Transient)
	TObjectPtr<UVestigeTitleSceneWidget> Scene;

	TSharedPtr<FNavigationConfig> NavigationConfig;
	TWeakPtr<FSlateUser> NavigationUser;
	bool bLeaving = false;
};
