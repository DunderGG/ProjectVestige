// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Farming/FarmGrid.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Player/VestigePlayerCharacter.h"
#include "Player/VestigePlayerState.h"

/** A player the way the game seats one, for tests of widgets that ask the farmer and the player's inventory. */
namespace VestigeTestSeatedFarmer
{
	struct FSeat
	{
		APlayerController* Controller = nullptr;
		AVestigePlayerCharacter* Farmer = nullptr;
		UVestigeInventoryComponent* Inventory = nullptr;
	};

	/**
	 * A player controller with a local player that possesses the game's farmer Blueprint, with the game's player state and its
	 * inventory. Needs Spawner.InitializeGameSubsystems() first. A widget made with the controller as its owner follows them.
	 */
	inline FSeat Seat(FActorTestSpawner& Spawner)
	{
		UClass* StateClass = LoadClass<AVestigePlayerState>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerState.BP_PlayerState_C"));
		UClass* FarmerClass =
			LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
		check(StateClass && FarmerClass && GEngine);
		AVestigePlayerState& PlayerState = Spawner.SpawnActor<AVestigePlayerState>(FActorSpawnParameters(), StateClass);
		PlayerState.DispatchBeginPlay();
		ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine, GEngine->LocalPlayerClass);
		APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
		Controller.Player = LocalPlayer;
		LocalPlayer->PlayerController = &Controller;
		Controller.PlayerState = &PlayerState;
		// The farmer's facing comes from the farm grid, so the grid is in play before he is.
		Spawner.SpawnActor<AFarmGrid>().DispatchBeginPlay();
		AVestigePlayerCharacter& Farmer = Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
		Farmer.DispatchBeginPlay();
		Controller.Possess(&Farmer);
		return {&Controller, &Farmer, PlayerState.GetInventory()};
	}
}

#endif // WITH_DEV_AUTOMATION_TESTS
