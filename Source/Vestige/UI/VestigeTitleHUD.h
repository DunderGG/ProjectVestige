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
class UVestigeTitleWidget;
enum class EVestigeTitleChoice : uint8;

/** Hosts only the title menu. The farm's HUD and player classes are not needed until travel. */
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
	void RequestStart(EVestigeTitleChoice Choice);
	void RequestQuit();
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& Error);
	void ShowFailure();

	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeLayoutWidget> LayoutWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UVestigeTitleWidget> TitleWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (AllowPrivateAccess = "true"))
	TSoftObjectPtr<UWorld> FarmMap;

	UPROPERTY(Transient)
	TObjectPtr<UVestigeLayoutWidget> Layout;

	UPROPERTY(Transient)
	TObjectPtr<UVestigeTitleWidget> Title;

	TSharedPtr<FNavigationConfig> NavigationConfig;
	TWeakPtr<FSlateUser> NavigationUser;
	bool bLeaving = false;
};
