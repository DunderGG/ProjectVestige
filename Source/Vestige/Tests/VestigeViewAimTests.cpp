// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Characters/VestigeConversationComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "EnhancedInputComponent.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmingComponent.h"
#include "Farming/FarmTargetingComponent.h"
#include "Farming/FarmTileState.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "Player/VestigeCharacterMovementComponent.h"
#include "Player/VestigeInputConfig.h"
#include "Player/VestigePlayerCharacter.h"
#include "Player/VestigePlayerState.h"
#include "Tests/VestigeTestInstantTools.h"
#include "Tests/VestigeTestInteractable.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeViewAimTests
{
	/** A held movement input of Axis (X to the right, Y forward, relative to the view), as Enhanced Input hands it to Move. */
	struct FMoveSample : FInputActionInstance
	{
		explicit FMoveSample(FVector2D Axis)
		{
			TriggerEvent = ETriggerEvent::Triggered;
			Value = FInputActionValue(Axis);
		}
	};

	TEST_CLASS(ViewAim, "Vestige")
	{
		FActorTestSpawner Spawner;
		FVestigeTestInstantTools InstantTools;
		AFarmGrid* Grid = nullptr;
		APlayerController* Controller = nullptr;
		AVestigePlayerCharacter* Farmer = nullptr;
		UFarmTargetingComponent* Targeting = nullptr;
		UFarmingComponent* Farming = nullptr;
		UVestigeInteractionComponent* Interaction = nullptr;
		UVestigeCharacterMovementComponent* Movement = nullptr;
		UVestigeInventoryComponent* Inventory = nullptr;
		UAbilitySystemComponent* AbilitySystem = nullptr;
		UEnhancedInputComponent* Input = nullptr;

		/** The tile the farmer stands on, in the middle of its square. */
		static inline const FIntPoint FarmerTile = FIntPoint(2, 1);

		/**
		 * The game's farmer and player state Blueprints, possessed, standing still in the middle of a tile of the default grid,
		 * facing along its X axis, with the view the same way and seen once.
		 */
		BEFORE_EACH()
		{
			ASSERT_THAT(IsTrue(InstantTools.Begin()));
			Spawner.InitializeGameSubsystems();
			Grid = &Spawner.SpawnActor<AFarmGrid>();
			Grid->DispatchBeginPlay();

			UClass* StateClass = LoadClass<AVestigePlayerState>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerState.BP_PlayerState_C"));
			UClass* FarmerClass =
				LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
			ASSERT_THAT(IsNotNull(StateClass));
			ASSERT_THAT(IsNotNull(FarmerClass));
			AVestigePlayerState& State = Spawner.SpawnActor<AVestigePlayerState>(FActorSpawnParameters(), StateClass);
			State.DispatchBeginPlay();
			Controller = &Spawner.SpawnActor<APlayerController>();
			Controller->PlayerState = &State;
			Farmer = &Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
			Farmer->DispatchBeginPlay();
			Farmer->SetActorLocationAndRotation(FVector(250.0, 150.0, 96.0), FRotator::ZeroRotator);
			Controller->Possess(Farmer);
			Farmer->GetCharacterMovement()->SetMovementMode(MOVE_Walking);

			Targeting = Farmer->FindComponentByClass<UFarmTargetingComponent>();
			Farming = Farmer->FindComponentByClass<UFarmingComponent>();
			Interaction = Farmer->FindComponentByClass<UVestigeInteractionComponent>();
			Movement = Farmer->GetCharacterMovement<UVestigeCharacterMovementComponent>();
			Inventory = State.GetInventory();
			AbilitySystem = State.GetAbilitySystemComponent();
			ASSERT_THAT(IsNotNull(Targeting));
			ASSERT_THAT(IsNotNull(Farming));
			ASSERT_THAT(IsNotNull(Interaction));
			ASSERT_THAT(IsNotNull(Movement));
			ASSERT_THAT(IsNotNull(Inventory));
			ASSERT_THAT(IsNotNull(AbilitySystem));

			Input = NewObject<UEnhancedInputComponent>(Farmer);
			Farmer->SetupPlayerInputComponentForTests(*Input);

			Targeting->AimAt(FVector::ForwardVector);
			Look(0.0);
			ASSERT_THAT(IsTrue(IsTargeting(1, 0)));
		}

		AFTER_EACH() { InstantTools.Restore(); }

		/** Turns the view to Yaw and hands it to the farmer, as the controller does each frame after the look input. */
		void Look(double Yaw)
		{
			Controller->SetControlRotation(FRotator(0.0, Yaw, 0.0));
			Farmer->FaceRotation(Controller->GetControlRotation());
		}

		void Send(const FGameplayTag& Tag, ETriggerEvent Event, const FInputActionInstance& Instance)
		{
			const UInputAction* Action = Farmer->GetInputConfigForTests()->FindNativeInputActionForTag(Tag, true);
			for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : Input->GetActionEventBindings())
			{
				if (Binding->GetAction() == Action && Binding->GetTriggerEvent() == Event)
				{
					Binding->Execute(Instance);
				}
			}
		}

		/** One frame of held movement input. The farmer isn't ticked, so he doesn't move. */
		void Walk(const FVector2D& Axis) { Send(VestigeGameplayTags::Input_Move, ETriggerEvent::Triggered, FMoveSample(Axis)); }

		/** Whether the target is the neighbour of the farmer's tile StepX, StepY away. */
		bool IsTargeting(int32 StepX, int32 StepY) const
		{
			return Targeting->GetTargetTile() == TOptional<FIntPoint>(FarmerTile + FIntPoint(StepX, StepY));
		}

		/** Whether the direction the farmer turns to without movement input is along X, Y. */
		bool IsTurnedTo(double X, double Y) const { return Movement->GetIdleFacing().Equals(FVector(X, Y, 0.0).GetSafeNormal(), 0.001); }

		void Hold(FName ItemId, int32 Count = 1)
		{
			FVestigeInventorySaveData Bag;
			Bag.Slots = {{0, ItemId, Count}};
			Bag.SelectedHotbarSlot = 0;
			ASSERT_THAT(IsTrue(Inventory->RestoreFromSaveData(Bag) == 0));
		}

		void TapUse()
		{
			Farming->StartUsingTool();
			Farming->StopUsingTool();
		}

		EFarmTileState StateAt(int32 StepX, int32 StepY) const { return Grid->GetTile(FarmerTile + FIntPoint(StepX, StepY))->GetState(); }

		/** An interactable beside the farmer, toward the grid's Y axis, which is 90 degrees off his start. */
		AVestigeTestInteractable& MakeInteractableBeside()
		{
			AVestigeTestInteractable& Interactable = Spawner.SpawnActor<AVestigeTestInteractable>();
			Interactable.SetActorLocation(Farmer->GetActorLocation() + FVector(0.0, 70.0, 0.0));
			Interactable.Offer(FText::FromString(TEXT("Open")), TEXT("Open"));
			return Interactable;
		}

		TEST_METHOD(TurningTheViewWhileStandingPicksTheTileAhead)
		{
			Look(90.0);
			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
			Look(180.0);
			ASSERT_THAT(IsTrue(IsTargeting(-1, 0)));
			Look(-135.0);
			ASSERT_THAT(IsTrue(IsTargeting(-1, -1)));
		}

		TEST_METHOD(ASmallTurnKeepsTheTilePickedByWalking)
		{
			// A sideways step aims 90 degrees off the view, so any taking over by the view would show.
			Walk(FVector2D(1.0, 0.0));
			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
			Look(0.0);

			Look(14.0);
			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
			Look(-14.0);
			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
			Look(16.0);
			ASSERT_THAT(IsTrue(IsTargeting(1, 0)));
		}

		TEST_METHOD(MovementTakesTheAimBackFromTheView)
		{
			Look(90.0);
			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));

			// To the right of a view along Y is back along X.
			Walk(FVector2D(1.0, 0.0));
			ASSERT_THAT(IsTrue(IsTargeting(-1, 0)));

			// The view has to turn 15 degrees again from where it is now.
			Look(90.0);
			Look(104.0);
			ASSERT_THAT(IsTrue(IsTargeting(-1, 0)));
			Look(106.0);
			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
		}

		TEST_METHOD(TurningTheViewWhileWalkingDoesNotCountAfterwards)
		{
			// One frame: the movement input first, then the frame's turn.
			Walk(FVector2D(0.0, 1.0));
			Look(80.0);

			Look(90.0);

			ASSERT_THAT(IsTrue(IsTargeting(1, 0)));
		}

		TEST_METHOD(TheTargetDoesNotFlickerAtABorder)
		{
			Look(25.0);
			ASSERT_THAT(IsTrue(IsTargeting(1, 0)));
			Look(29.0);
			ASSERT_THAT(IsTrue(IsTargeting(1, 1)));
			Look(20.0);
			ASSERT_THAT(IsTrue(IsTargeting(1, 1)));
			Look(16.0);
			ASSERT_THAT(IsTrue(IsTargeting(1, 0)));
		}

		TEST_METHOD(HoldingTheUseKeyKeepsTheTargetUntilItIsReleased)
		{
			// On a tilled tile the held hoe waits for another target, which looking round must not give it.
			Grid->GetField()->Till(FarmerTile + FIntPoint(1, 0));
			Hold(TEXT("Base.Hoe"));
			Farming->StartUsingTool();

			for (double Yaw = 45.0; Yaw <= 450.0; Yaw += 45.0)
			{
				Look(Yaw);
				ASSERT_THAT(IsTrue(IsTargeting(1, 0)));
			}
			ASSERT_THAT(IsTrue(StateAt(0, 1) == EFarmTileState::Grass));
			ASSERT_THAT(IsTrue(StateAt(1, 1) == EFarmTileState::Grass));

			Farming->StopUsingTool();
			Look(90.0);
			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
		}

		TEST_METHOD(LookingAtAnInteractableFocusesItAtOnce)
		{
			AVestigeTestInteractable& Interactable = MakeInteractableBeside();
			Interaction->Scan();
			ASSERT_THAT(IsNull(Interaction->GetFocusedActor()));

			// No time passes, so the scan's timer can't have run.
			Look(90.0);
			ASSERT_THAT(IsTrue(Interaction->GetFocusedActor() == &Interactable));
			Look(0.0);
			ASSERT_THAT(IsNull(Interaction->GetFocusedActor()));
		}

		TEST_METHOD(LookingDoesNotTurnTheFarmer)
		{
			Walk(FVector2D(0.0, 1.0));
			Look(0.0);

			Look(90.0);
			Look(180.0);

			ASSERT_THAT(IsTrue(IsTargeting(-1, 0)));
			ASSERT_THAT(IsTrue(IsTurnedTo(1.0, 0.0)));
		}

		TEST_METHOD(AToolUseTurnsTheFarmerToItsTile)
		{
			Hold(TEXT("Base.Hoe"));
			Look(135.0);

			TapUse();

			ASSERT_THAT(IsTrue(StateAt(-1, 1) == EFarmTileState::Tilled));
			ASSERT_THAT(IsTrue(IsTurnedTo(-1.0, 1.0)));
		}

		TEST_METHOD(LookingOnDuringASwingKeepsTheFarmerOnItsTile)
		{
			Hold(TEXT("Base.Hoe"));
			TapUse();
			ASSERT_THAT(IsTrue(AbilitySystem->HasMatchingGameplayTag(VestigeGameplayTags::State_UsingTool)));

			Look(90.0);

			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
			ASSERT_THAT(IsTrue(IsTurnedTo(1.0, 0.0)));
		}

		TEST_METHOD(ARefusedUseDoesNotTurnTheFarmer)
		{
			Grid->GetField()->Till(FarmerTile + FIntPoint(0, 1));
			Hold(TEXT("Base.Hoe"));
			Walk(FVector2D(0.0, 1.0));
			Look(0.0);
			Look(90.0);

			TapUse();

			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
			ASSERT_THAT(IsTrue(IsTurnedTo(1.0, 0.0)));
		}

		TEST_METHOD(PlacingTurnsTheFarmerToTheTile)
		{
			const FPrimaryAssetId Sprinkler(UVestigeItemData::AssetType, TEXT("Base.Sprinkler"));
			Hold(Sprinkler.PrimaryAssetName, 2);
			Walk(FVector2D(0.0, 1.0));
			Look(0.0);
			Look(90.0);

			Send(VestigeGameplayTags::Input_UseTool, ETriggerEvent::Started, FInputActionInstance());

			ASSERT_THAT(AreEqual(Inventory->GetItemCount(Sprinkler), 1));
			ASSERT_THAT(IsTrue(IsTurnedTo(0.0, 1.0)));

			// With no tile in the view's direction there is nowhere to place it and nothing to turn to.
			Farmer->SetActorLocation(FVector(250.0, 50.0, 96.0));
			Look(-90.0);
			ASSERT_THAT(IsFalse(Targeting->GetTargetTile().IsSet()));
			Send(VestigeGameplayTags::Input_UseTool, ETriggerEvent::Started, FInputActionInstance());
			ASSERT_THAT(IsTrue(IsTurnedTo(0.0, 1.0)));
		}

		TEST_METHOD(InteractingTurnsTheFarmerToTheAim)
		{
			AVestigeTestInteractable& Interactable = MakeInteractableBeside();
			Walk(FVector2D(0.0, 1.0));
			Look(0.0);
			Look(90.0);
			ASSERT_THAT(IsTrue(IsTurnedTo(1.0, 0.0)));

			ASSERT_THAT(IsTrue(Interaction->InteractWithFocus()));

			ASSERT_THAT(IsTrue(Interactable.GetInteractions().Num() == 1));
			ASSERT_THAT(IsTrue(IsTurnedTo(0.0, 1.0)));
		}

		TEST_METHOD(ATalkKeepsTheFarmerOnTheSpeaker)
		{
			UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			const UVestigeCharacterData* Hob =
				Catalog->Find<UVestigeCharacterData>(FPrimaryAssetId(UVestigeCharacterData::AssetType, TEXT("Base.Hob")));
			ASSERT_THAT(IsNotNull(Hob));
			UVestigeConversationComponent* Talk = UVestigeConversationComponent::Find(Farmer);
			ASSERT_THAT(IsNotNull(Talk));
			AActor& Speaker = Spawner.SpawnActor<AActor>();
			USceneComponent* Root = NewObject<USceneComponent>(&Speaker);
			Speaker.SetRootComponent(Root);
			Root->RegisterComponent();
			Speaker.SetActorLocation(Farmer->GetActorLocation() + FVector(0.0, 80.0, 0.0));

			// The view has taken over before the talk starts.
			Look(180.0);
			ASSERT_THAT(IsTrue(Talk->StartConversation(Speaker, *Hob)));
			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
			ASSERT_THAT(IsTrue(IsTurnedTo(0.0, 1.0)));

			// It has to turn again before it aims, during the talk and after it.
			Look(180.0);
			Look(190.0);
			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
			Talk->EndConversation();
			Look(190.0);
			ASSERT_THAT(IsTrue(IsTargeting(0, 1)));
			Look(200.0);
			ASSERT_THAT(IsTrue(IsTargeting(-1, 0)));
			ASSERT_THAT(IsTrue(IsTurnedTo(0.0, 1.0)));
		}
	};
}

#endif
