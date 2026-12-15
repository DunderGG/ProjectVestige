// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Player/VestigePauseStateSource.h"
#include "VestigePlayerController.generated.h"

class UInputMappingContext;
class UVestigeInputConfig;

/**
 * The player's will (Architecture.md, section 2): makes UVestigeCheatManager its cheat manager outside Shipping. The pawn
 * adds the mapping contexts for its body (moving, looking, farming) while it is possessed; the controller adds the menus': the key
 * that opens the settings screen (IMC_Menu, bound by the input tag Vestige.Input.Settings) while it is the local player's controller.
 * A menu isn't the body's, so it works whether or not a pawn is possessed.
 */
UCLASS()
class AVestigePlayerController : public APlayerController, public IVestigePauseStateSource
{
	GENERATED_BODY()

public:
	AVestigePlayerController();

	/** Asks the HUD for the settings screen, as the menu key does. Logs an error without a Vestige HUD. */
	void RequestSettings();

	/** The HUD listens to actual pause transitions through this native contract. */
	virtual FOnVestigePauseStateChanged& GetPauseStateChanged() override { return PauseStateChanged; }

	virtual bool SetPause(bool bPause, FCanUnpause CanUnpauseDelegate = FCanUnpause()) override;

protected:
	/** Adds IMC_Menu for a local player and binds the menu key. */
	virtual void SetupInputComponent() override;

	/** Removes IMC_Menu. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Broadcast only when SetPause changes the actual pause state. */
	FOnVestigePauseStateChanged PauseStateChanged;

	/** Which action each menu input tag means (DA_InputConfig_Menu). Hard-referenced: tiny and needed at once. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UVestigeInputConfig> InputConfig;

	/** The keys that open the menus (IMC_Menu), added at priority 0 for a local player. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UInputMappingContext> MenuMappingContext;
};
