// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Camera/CameraComponent.h"
#include "Characters/VestigeConversationComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Content/VestigeToolData.h"
#include "Content/VestigeToolFragment.h"
#include "CQTest.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmingComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "Player/VestigeCharacterMovementComponent.h"
#include "Player/VestigeKeyHints.h"
#include "Player/VestigePlayerCharacter.h"
#include "Player/VestigePlayerState.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigePlayerCharacterTests
{
	TEST_CLASS(PlayerCharacter, "Vestige")
	{
		FActorTestSpawner Spawner;

		/** The content catalogue lives in the game instance. */
		BEFORE_EACH() { Spawner.InitializeGameSubsystems(); }

		/** An inventory with SlotCount slots on Owner, with Items made known to the content catalogue. */
		UVestigeInventoryComponent* MakeInventory(AActor& Owner, int32 SlotCount, TConstArrayView<const UVestigeItemData*> Items)
		{
			UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			for (const UVestigeItemData* Item : Items)
			{
				Catalog->AddForTests(*Item);
			}
			UVestigeInventoryComponent* Inventory = NewObject<UVestigeInventoryComponent>(&Owner);
			Inventory->ResetForTests(SlotCount);
			return Inventory;
		}

		/** The game's character Blueprint, which names the input config and the mapping contexts the native class lacks. */
		static UClass* LoadFarmerClass()
		{
			return LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
		}

		/** A farmer spawned from the game's character Blueprint, not begun play. */
		AVestigePlayerCharacter& SpawnBlueprintFarmer()
		{
			UClass* FarmerClass = LoadFarmerClass();
			check(FarmerClass);
			return Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
		}

		TEST_METHOD(TheInteractKeyFollowsTheDevice)
		{
			const AVestigePlayerCharacter& Farmer = SpawnBlueprintFarmer();

			ASSERT_THAT(IsTrue(Farmer.GetInteractKey(EVestigeHintDevice::KeyboardAndMouse).ToString() == TEXT("F")));
			ASSERT_THAT(IsTrue(Farmer.GetInteractKey(EVestigeHintDevice::Gamepad).ToString() == TEXT("B")));
		}

		TEST_METHOD(MovementInputRampsInFromThePress)
		{
			constexpr float RampSeconds = 0.15f;

			ASSERT_THAT(IsTrue(AVestigePlayerCharacter::GetMoveInputScale(0.f, RampSeconds) == 0.f));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(AVestigePlayerCharacter::GetMoveInputScale(RampSeconds * 0.5f, RampSeconds), 0.5f)));
			ASSERT_THAT(IsTrue(AVestigePlayerCharacter::GetMoveInputScale(RampSeconds, RampSeconds) == 1.f));
			ASSERT_THAT(IsTrue(AVestigePlayerCharacter::GetMoveInputScale(2.f, RampSeconds) == 1.f));
			ASSERT_THAT(IsTrue(AVestigePlayerCharacter::GetMoveInputScale(TNumericLimits<float>::Max(), RampSeconds) == 1.f));
		}

		TEST_METHOD(WithoutARampTheInputIsFullAtOnce) { ASSERT_THAT(IsTrue(AVestigePlayerCharacter::GetMoveInputScale(0.f, 0.f) == 1.f)); }

		TEST_METHOD(TheFarmerTurnsWithTheVestigeMovementComponent)
		{
			const AVestigePlayerCharacter& Farmer = Spawner.SpawnActor<AVestigePlayerCharacter>();

			const UVestigeCharacterMovementComponent* Movement = Farmer.GetCharacterMovement<UVestigeCharacterMovementComponent>();
			ASSERT_THAT(IsNotNull(Movement));
			ASSERT_THAT(IsTrue(Movement->RotationRate.Yaw == VestigeMovement::TurnDegreesPerSecond));
		}

		TEST_METHOD(TheCameraOrbitsTheFarmerIndependentlyOfFacing)
		{
			const AVestigePlayerCharacter& Farmer = SpawnBlueprintFarmer();
			const USpringArmComponent* Arm = Farmer.FindComponentByClass<USpringArmComponent>();
			const UCameraComponent* Camera = Farmer.FindComponentByClass<UCameraComponent>();
			ASSERT_THAT(IsNotNull(Arm));
			ASSERT_THAT(IsNotNull(Camera));
			ASSERT_THAT(IsTrue(Arm->GetAttachParent() == Farmer.GetRootComponent()));
			ASSERT_THAT(IsTrue(Arm->bUsePawnControlRotation && Arm->TargetArmLength > 0.f));
			ASSERT_THAT(IsTrue(Camera->GetAttachParent() == Arm && Camera->GetAttachSocketName() == USpringArmComponent::SocketName));
			ASSERT_THAT(IsFalse(Camera->bUsePawnControlRotation));
			ASSERT_THAT(
				IsFalse(Farmer.bUseControllerRotationYaw || Farmer.bUseControllerRotationPitch || Farmer.bUseControllerRotationRoll));
			ASSERT_THAT(IsTrue(Farmer.GetCharacterMovement()->bOrientRotationToMovement));
		}

		TEST_METHOD(HoldingTheUseKeyHalvesTheWalkingSpeed)
		{
			AVestigePlayerCharacter& Farmer = Spawner.SpawnActor<AVestigePlayerCharacter>();
			Farmer.DispatchBeginPlay();
			UVestigeCharacterMovementComponent* Movement = Farmer.GetCharacterMovement<UVestigeCharacterMovementComponent>();
			UFarmingComponent* Farming = Farmer.FindComponentByClass<UFarmingComponent>();
			ASSERT_THAT(IsNotNull(Movement));
			ASSERT_THAT(IsNotNull(Farming));
			Movement->SetMovementMode(MOVE_Walking);
			const float WalkSpeed = Movement->GetMaxSpeed();

			// As the farming component announces the key when a tool is in hand (with nothing in hand the walk isn't slowed).
			Farming->OnToolUseHeldChanged.Broadcast(true);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Movement->GetMaxSpeed(), WalkSpeed * 0.5f)));

			Farming->OnToolUseHeldChanged.Broadcast(false);
			ASSERT_THAT(IsTrue(Movement->GetMaxSpeed() == WalkSpeed));
		}

		TEST_METHOD(HoldingTheUseKeySlowsJumpsToo)
		{
			AVestigePlayerCharacter& Farmer = Spawner.SpawnActor<AVestigePlayerCharacter>();
			Farmer.DispatchBeginPlay();
			UVestigeCharacterMovementComponent* Movement = Farmer.GetCharacterMovement<UVestigeCharacterMovementComponent>();
			UFarmingComponent* Farming = Farmer.FindComponentByClass<UFarmingComponent>();
			ASSERT_THAT(IsNotNull(Movement));
			ASSERT_THAT(IsNotNull(Farming));
			Movement->SetMovementMode(MOVE_Falling);
			const float FallingSpeed = Movement->GetMaxSpeed();

			Farming->OnToolUseHeldChanged.Broadcast(true);

			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Movement->GetMaxSpeed(), FallingSpeed * 0.5f)));
		}

		TEST_METHOD(TheFarmerBlueprintTurnsWithTheVestigeMovementComponent)
		{
			const UClass* FarmerClass =
				LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
			ASSERT_THAT(IsNotNull(FarmerClass));

			// The Blueprint's rate is tuning, so any rate that turns at all passes.
			const UVestigeCharacterMovementComponent* Movement =
				FarmerClass->GetDefaultObject<AVestigePlayerCharacter>()->GetCharacterMovement<UVestigeCharacterMovementComponent>();
			ASSERT_THAT(IsNotNull(Movement));
			ASSERT_THAT(IsTrue(Movement->RotationRate.Yaw > 0.f));
		}

		TEST_METHOD(TheHotbarKeysNameEverySlot)
		{
			AVestigePlayerCharacter& Farmer = SpawnBlueprintFarmer();

			// One text per hotbar slot, the keys 1 to 9, empty slots included (the slot widget shows the key of an empty slot too).
			const TArray<FText> Keys = Farmer.GetHotbarSlotKeys(EVestigeHintDevice::KeyboardAndMouse);
			ASSERT_THAT(IsTrue(Keys.Num() == 9));
			ASSERT_THAT(IsTrue(Keys[0].ToString() == EKeys::One.GetDisplayName(false).ToString()));
			ASSERT_THAT(IsTrue(Keys[2].ToString() == EKeys::Three.GetDisplayName(false).ToString()));

			// The gamepad has no slot keys: it steps.
			for (const FText& Key : Farmer.GetHotbarSlotKeys(EVestigeHintDevice::Gamepad))
			{
				ASSERT_THAT(IsTrue(Key.IsEmpty()));
			}
		}

		TEST_METHOD(TheGamepadHotbarKeysAreTheStepKeys)
		{
			AVestigePlayerCharacter& Farmer = SpawnBlueprintFarmer();

			FText Previous;
			FText Next;
			ASSERT_THAT(IsTrue(Farmer.GetHotbarStepKeys(EVestigeHintDevice::Gamepad, Previous, Next)));
			ASSERT_THAT(IsTrue(Previous.ToString() == TEXT("LB")));
			ASSERT_THAT(IsTrue(Next.ToString() == TEXT("RB")));
		}

		/** The step hint under the prompt: both keys as one text, or "D-pad" for the D-pad's left and right. */
		TEST_METHOD(TheStepKeysAreQAndROrTheDPad)
		{
			AVestigePlayerCharacter& Farmer = SpawnBlueprintFarmer();

			ASSERT_THAT(AreEqual(Farmer.GetStepKeys(EVestigeHintDevice::KeyboardAndMouse).ToString(), FString(TEXT("Q / R"))));
			ASSERT_THAT(AreEqual(Farmer.GetStepKeys(EVestigeHintDevice::Gamepad).ToString(), FString(TEXT("D-pad"))));
		}

		TEST_METHOD(AKeyPairNameNeedsBothKeys)
		{
			ASSERT_THAT(AreEqual(VestigeKeyHints::GetKeyPairName(EKeys::Q, EKeys::R).ToString(), FString(TEXT("Q / R"))));
			ASSERT_THAT(AreEqual(
				VestigeKeyHints::GetKeyPairName(EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right).ToString(), FString(TEXT("D-pad"))));
			// Other pad keys are named one by one.
			ASSERT_THAT(AreEqual(VestigeKeyHints::GetKeyPairName(EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder).ToString(),
				FString(TEXT("LB / RB"))));
			ASSERT_THAT(IsTrue(VestigeKeyHints::GetKeyPairName(FKey(), EKeys::R).IsEmpty()));
			ASSERT_THAT(IsTrue(VestigeKeyHints::GetKeyPairName(EKeys::Q, FKey()).IsEmpty()));
		}

		TEST_METHOD(WithoutAnInputConfigTheHintsAreEmpty)
		{
			// The native class names no input config; asking for hints is quiet (an error here would fail the test).
			AVestigePlayerCharacter& Farmer = Spawner.SpawnActor<AVestigePlayerCharacter>();
			UVestigeItemData& Hoe = Spawner.SpawnObject<UVestigeItemData>();
			Hoe.SetContentIdForTests(TEXT("Base.Hoe"));
			UVestigeInventoryComponent* Inventory = MakeInventory(Farmer, 12, {&Hoe});
			FVestigeInventorySaveData Bag;
			Bag.Slots = {{0, Hoe.GetContentId(), 1}};
			Inventory->RestoreFromSaveData(Bag);

			for (const EVestigeHintDevice Device : {EVestigeHintDevice::KeyboardAndMouse, EVestigeHintDevice::Gamepad})
			{
				for (const FText& Key : Farmer.GetHotbarSlotKeys(Device))
				{
					ASSERT_THAT(IsTrue(Key.IsEmpty()));
				}
				ASSERT_THAT(IsTrue(Farmer.GetInteractKey(Device).IsEmpty()));
				ASSERT_THAT(IsTrue(Farmer.GetStepKeys(Device).IsEmpty()));
			}
		}

		TEST_METHOD(UnpossessingReleasesTheUseKey)
		{
			// The setup of Vestige.Farming.AFarmerPossessedBeforeBeginPlayFollowsTheHand: the game's player state, with its
			// inventory and ability system, and the farmer Blueprint possessed by a player controller.
			UClass* PlayerStateClass =
				LoadClass<AVestigePlayerState>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerState.BP_PlayerState_C"));
			ASSERT_THAT(IsNotNull(PlayerStateClass));
			AVestigePlayerState& PlayerState = Spawner.SpawnActor<AVestigePlayerState>(FActorSpawnParameters(), PlayerStateClass);
			PlayerState.DispatchBeginPlay();
			UVestigeInventoryComponent* Inventory = PlayerState.GetInventory();
			ASSERT_THAT(IsNotNull(Inventory));
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.PlayerState = &PlayerState;
			AVestigePlayerCharacter& Farmer = SpawnBlueprintFarmer();
			Controller.Possess(&Farmer);
			Farmer.DispatchBeginPlay();
			UVestigeCharacterMovementComponent* Movement = Farmer.GetCharacterMovement<UVestigeCharacterMovementComponent>();
			UFarmingComponent* Farming = Farmer.FindComponentByClass<UFarmingComponent>();
			ASSERT_THAT(IsNotNull(Movement));
			ASSERT_THAT(IsNotNull(Farming));
			Movement->SetMovementMode(MOVE_Walking);
			const float WalkSpeed = Movement->GetMaxSpeed();
			FVestigeInventorySaveData Bag;
			Bag.Slots = {{0, TEXT("Base.Hoe"), 1}};
			ASSERT_THAT(IsTrue(Inventory->RestoreFromSaveData(Bag) == 0));
			TArray<bool> HeldChanges;
			const FDelegateHandle Recorder = Farming->OnToolUseHeldChanged.AddLambda(
				[&HeldChanges](bool bHeld)
				{
					HeldChanges.Add(bHeld);
				});

			Farming->StartUsingTool();
			ASSERT_THAT(IsTrue(HeldChanges.Num() == 1 && HeldChanges[0]));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Movement->GetMaxSpeed(), WalkSpeed * 0.5f)));

			Controller.UnPossess();

			// The input component, with the key's release binding, is gone, so only UnPossessed can release the key.
			ASSERT_THAT(IsTrue(HeldChanges.Num() == 2 && !HeldChanges[1]));
			ASSERT_THAT(IsTrue(Movement->GetMaxSpeed() == WalkSpeed));
			Farming->OnToolUseHeldChanged.Remove(Recorder);
		}

		// ---- The bag key ----

		/** A farmer from the game's Blueprint, possessed by a controller that has a BP_PlayerState, in play. */
		AVestigePlayerCharacter& SpawnPossessedFarmer(AVestigePlayerState*& OutPlayerState)
		{
			UClass* PlayerStateClass =
				LoadClass<AVestigePlayerState>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerState.BP_PlayerState_C"));
			check(PlayerStateClass);
			OutPlayerState = &Spawner.SpawnActor<AVestigePlayerState>(FActorSpawnParameters(), PlayerStateClass);
			OutPlayerState->DispatchBeginPlay();
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.PlayerState = OutPlayerState;
			// The farmer's facing comes from the farm grid, so the grid is in play before he is.
			Spawner.SpawnActor<AFarmGrid>().DispatchBeginPlay();
			AVestigePlayerCharacter& Farmer = SpawnBlueprintFarmer();
			Farmer.DispatchBeginPlay();
			Controller.Possess(&Farmer);
			return Farmer;
		}

		TEST_METHOD(TheBagKeyAsksForTheBag)
		{
			AVestigePlayerState* PlayerState = nullptr;
			AVestigePlayerCharacter& Farmer = SpawnPossessedFarmer(PlayerState);
			int32 Requests = 0;
			Farmer.OnBagRequested.AddLambda(
				[&Requests]()
				{
					++Requests;
				});

			Farmer.RequestBag();

			// The farmer knows no widget: the HUD listens and shows the screen.
			ASSERT_THAT(IsTrue(Requests == 1));
		}

		TEST_METHOD(TheBagKeyDoesNothingDuringATalk)
		{
			AVestigePlayerState* PlayerState = nullptr;
			AVestigePlayerCharacter& Farmer = SpawnPossessedFarmer(PlayerState);
			UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			const UVestigeCharacterData* Hob =
				Catalog->Find<UVestigeCharacterData>(FPrimaryAssetId(UVestigeCharacterData::AssetType, TEXT("Base.Hob")));
			ASSERT_THAT(IsNotNull(Hob));
			UVestigeConversationComponent* Talk = UVestigeConversationComponent::Find(&Farmer);
			ASSERT_THAT(IsNotNull(Talk));
			ASSERT_THAT(IsTrue(Talk->StartConversation(Spawner.SpawnActor<AActor>(), *Hob)));
			int32 Requests = 0;
			Farmer.OnBagRequested.AddLambda(
				[&Requests]()
				{
					++Requests;
				});

			Farmer.RequestBag();

			ASSERT_THAT(IsTrue(Requests == 0));

			// After the talk the key works again.
			Talk->EndConversation();
			Farmer.RequestBag();
			ASSERT_THAT(IsTrue(Requests == 1));
		}

		TEST_METHOD(TheBagKeyIsNamedOnEachDevice)
		{
			const AVestigePlayerCharacter& Farmer = SpawnBlueprintFarmer();

			ASSERT_THAT(AreEqual(Farmer.GetBagKey(EVestigeHintDevice::KeyboardAndMouse).ToString(), FString(TEXT("Tab"))));
			ASSERT_THAT(AreEqual(Farmer.GetBagKey(EVestigeHintDevice::Gamepad).ToString(), FString(TEXT("Y"))));
		}

		// ---- The action keys and the use rule ----

		TEST_METHOD(ActionKeysFollowTheDevice)
		{
			const AVestigePlayerCharacter& Farmer = SpawnBlueprintFarmer();

			ASSERT_THAT(AreEqual(Farmer.GetActionKey(VestigeGameplayTags::Input_UseTool, EVestigeHintDevice::KeyboardAndMouse).ToString(),
				FString(TEXT("E"))));
			ASSERT_THAT(AreEqual(
				Farmer.GetActionKey(VestigeGameplayTags::Input_UseTool, EVestigeHintDevice::Gamepad).ToString(), FString(TEXT("X"))));
			ASSERT_THAT(AreEqual(Farmer.GetActionKey(VestigeGameplayTags::Input_Bag, EVestigeHintDevice::KeyboardAndMouse).ToString(),
				FString(TEXT("Tab"))));
			ASSERT_THAT(
				AreEqual(Farmer.GetActionKey(VestigeGameplayTags::Input_Bag, EVestigeHintDevice::Gamepad).ToString(), FString(TEXT("Y"))));

			// The interact key is the same lookup.
			ASSERT_THAT(IsTrue(Farmer.GetActionKey(VestigeGameplayTags::Input_Interact, EVestigeHintDevice::Gamepad)
					.EqualTo(Farmer.GetInteractKey(EVestigeHintDevice::Gamepad))));
		}

		TEST_METHOD(AnActionKeyWithoutABindingIsEmpty)
		{
			const AVestigePlayerCharacter& Farmer = SpawnBlueprintFarmer();

			ASSERT_THAT(IsTrue(Farmer.GetActionKey(FGameplayTag(), EVestigeHintDevice::KeyboardAndMouse).IsEmpty()));
			ASSERT_THAT(IsTrue(Farmer.GetActionKey(FGameplayTag(), EVestigeHintDevice::Gamepad).IsEmpty()));
		}

		TEST_METHOD(TheUseKeyHasAUseOnlyForAToolOrPlaceable)
		{
			AVestigePlayerState* PlayerState = nullptr;
			AVestigePlayerCharacter& Farmer = SpawnPossessedFarmer(PlayerState);
			UVestigeInventoryComponent* Inventory = PlayerState->GetInventory();
			ASSERT_THAT(IsNotNull(Inventory));
			UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			UVestigeItemData& Crop = Spawner.SpawnObject<UVestigeItemData>();
			Crop.SetContentIdForTests(TEXT("Test.Crop"));
			UVestigeItemData& Ghost = Spawner.SpawnObject<UVestigeItemData>();
			Ghost.SetContentIdForTests(TEXT("Test.Ghost"));
			UVestigeToolFragment* GhostTool = NewObject<UVestigeToolFragment>(&Ghost);
			GhostTool->SetToolIdForTests(FPrimaryAssetId(UVestigeToolData::AssetType, TEXT("Test.NoSuchTool")));
			Ghost.AddFragmentForTests(GhostTool);
			ASSERT_THAT(IsTrue(Catalog->AddForTests(Crop)));
			ASSERT_THAT(IsTrue(Catalog->AddForTests(Ghost)));
			FVestigeInventorySaveData Bag;
			Bag.Slots = {{0, TEXT("Base.Hoe"), 1}, {1, TEXT("Base.Sprinkler"), 1}, {2, TEXT("Base.TurnipSeeds"), 5},
				{3, Crop.GetContentId(), 3}, {4, Ghost.GetContentId(), 1}};
			ASSERT_THAT(IsTrue(Inventory->RestoreFromSaveData(Bag) == 0));

			ASSERT_THAT(IsTrue(Inventory->SelectHotbarSlot(0)));
			ASSERT_THAT(IsTrue(Farmer.HasUseForItemInHand()));
			ASSERT_THAT(IsTrue(Inventory->SelectHotbarSlot(1)));
			ASSERT_THAT(IsTrue(Farmer.HasUseForItemInHand()));

			// A harvested crop, a tool fragment naming a tool the catalogue lacks, and an empty hand: the press would do nothing.
			for (const int32 Slot : {3, 4, 5})
			{
				ASSERT_THAT(IsTrue(Inventory->SelectHotbarSlot(Slot)));
				ASSERT_THAT(IsFalse(Farmer.HasUseForItemInHand(), *FString::Printf(TEXT("slot %d"), Slot)));
			}
		}
	};
}

#endif
