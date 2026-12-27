// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Game/VestigePlayerController.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Player/VestigeCheatManager.h"
#include "Player/VestigeInputConfig.h"
#include "Player/VestigeInputLog.h"
#include "UI/VestigeHUD.h"

namespace VestigeMenuInput
{
	/** Below the pawn's contexts and every screen's (VestigeUI::ScreenInputMappingPriority): a screen's keys win while it is open. */
	constexpr int32 MenuMappingPriority = 0;
}

AVestigePlayerController::AVestigePlayerController()
{
#if UE_WITH_CHEAT_MANAGER
	// The developer console commands. The engine never creates a cheat manager in Shipping builds.
	CheatClass = UVestigeCheatManager::StaticClass();
#endif
}

bool AVestigePlayerController::SetPause(bool bPause, FCanUnpause CanUnpauseDelegate)
{
	const bool bWasPaused = IsPaused();
	const bool bResult = Super::SetPause(bPause, MoveTemp(CanUnpauseDelegate));
	const bool bIsPaused = IsPaused();
	if (bWasPaused != bIsPaused)
	{
		PauseStateChanged.Broadcast(bIsPaused);
	}
	return bResult;
}

void AVestigePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// Only the local player has keys: a controller without a local player has nothing to add them to.
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!LocalPlayer)
	{
		return;
	}

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!InputConfig || !EnhancedInput)
	{
		VESTIGE_LOG(this, LogVestigeInput, Error, "No Input Config is set on the player controller, so the menu key isn't bound.");
	}
	else if (const UInputAction* SettingsAction = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_Settings, true))
	{
		EnhancedInput->BindAction(SettingsAction, ETriggerEvent::Started, this, &AVestigePlayerController::RequestPauseMenu);
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
		Subsystem && MenuMappingContext)
	{
		// Registered with the player's Enhanced Input user settings, as the pawn's contexts are.
		FModifyContextOptions Options;
		Options.bNotifyUserSettings = true;
		Subsystem->AddMappingContext(MenuMappingContext, VestigeMenuInput::MenuMappingPriority, Options);
	}
}

void AVestigePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const ULocalPlayer* LocalPlayer = GetLocalPlayer(); LocalPlayer && MenuMappingContext)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Subsystem->RemoveMappingContext(MenuMappingContext);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AVestigePlayerController::RequestPauseMenu()
{
	AVestigeHUD* VestigeHud = Cast<AVestigeHUD>(GetHUD());
	if (!VestigeHud)
	{
		VESTIGE_LOG(this, LogVestigeInput, Error, "The player has no Vestige HUD, so the pause menu can't open.");
		return;
	}
	VestigeHud->ShowPauseMenu();
}
