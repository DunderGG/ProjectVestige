// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Components/ActorTestSpawner.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "CQTest.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "Farming/VestigeBed.h"
#include "Farming/VestigeRestComponent.h"
#include "Game/VestigeGameMode.h"
#include "Interaction/VestigeInteractable.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "Player/VestigeInputConfig.h"
#include "Player/VestigePlayerCharacter.h"
#include "Player/VestigePlayerState.h"
#include "Tests/VestigeTestInteractable.h"
#include "Time/VestigeClockSubsystem.h"

#define LOCTEXT_NAMESPACE "VestigeInteractionTests"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeInteractionTests
{
	const FName Open(TEXT("Open"));
	const FName Take(TEXT("Take"));

	TEST_CLASS(Interaction, "Vestige")
	{
		FActorTestSpawner Spawner;

		/**
		 * An actor at the origin facing along X, with an interaction component, which looks for interactables only when a test
		 * scans. It has a root, so a test can turn it.
		 */
		UVestigeInteractionComponent& MakeInteractor()
		{
			AActor& Interactor = Spawner.SpawnActor<AActor>();
			USceneComponent* Root = NewObject<USceneComponent>(&Interactor);
			Interactor.SetRootComponent(Root);
			Root->RegisterComponent();
			UVestigeInteractionComponent* Interaction = NewObject<UVestigeInteractionComponent>(&Interactor);
			Interaction->RegisterComponent();
			return *Interaction;
		}

		/** An interactable at Distance cm from the origin along X, offering Action when Action is set. */
		AVestigeTestInteractable& MakeInteractable(float Distance, FName Action = NAME_None)
		{
			AVestigeTestInteractable& Interactable = Spawner.SpawnActor<AVestigeTestInteractable>();
			Interactable.SetActorLocation(FVector(Distance, 0.f, 0.f));
			if (!Action.IsNone())
			{
				Interactable.Offer(FText::FromName(Action), Action);
			}
			return Interactable;
		}

		TEST_METHOD(TheInteractableChannelAndProfileAreConfigured)
		{
			const UCollisionProfile* Profiles = UCollisionProfile::Get();
			FCollisionResponseTemplate Profile;

			ASSERT_THAT(IsTrue(Profiles->ReturnChannelNameFromContainerIndex(VestigeInteraction::ObjectChannel) == TEXT("Interactable")));
			ASSERT_THAT(IsTrue(Profiles->GetProfileTemplate(VestigeInteraction::CollisionProfile, Profile)));
			ASSERT_THAT(IsTrue(Profile.ObjectType == VestigeInteraction::ObjectChannel));
		}

		TEST_METHOD(FocusesTheNearestInteractableWithOptions)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			MakeInteractable(80.f, Take);
			AVestigeTestInteractable& Nearest = MakeInteractable(40.f, Open);

			Interaction.Scan();

			ASSERT_THAT(IsTrue(Interaction.GetFocusedActor() == &Nearest));
			ASSERT_THAT(IsTrue(Interaction.GetFocusedOption().Action == Open));
		}

		TEST_METHOD(SkipsAnInteractableThatOffersNothing)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			MakeInteractable(40.f);
			AVestigeTestInteractable& Offering = MakeInteractable(80.f, Open);

			Interaction.Scan();

			ASSERT_THAT(IsTrue(Interaction.GetFocusedActor() == &Offering));
		}

		TEST_METHOD(IgnoresInteractablesOutOfRange)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			MakeInteractable(500.f, Open);

			Interaction.Scan();

			ASSERT_THAT(IsNull(Interaction.GetFocusedActor()));
			ASSERT_THAT(IsTrue(Interaction.GetFocusedOption().Action.IsNone()));
		}

		TEST_METHOD(BroadcastsOnlyWhenTheFocusChanges)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AVestigeTestInteractable& Interactable = MakeInteractable(40.f, Open);
			int32 Changes = 0;
			Interaction.OnFocusChanged.AddLambda(
				[&Changes]()
				{
					++Changes;
				});

			Interaction.Scan();
			Interaction.Scan();
			ASSERT_THAT(IsTrue(Changes == 1));

			Interactable.SetActorLocation(FVector(500.f, 0.f, 0.f));
			Interaction.Scan();
			ASSERT_THAT(IsTrue(Changes == 2));
			ASSERT_THAT(IsNull(Interaction.GetFocusedActor()));
		}

		TEST_METHOD(InteractingUsesTheFirstOption)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AVestigeTestInteractable& Interactable = MakeInteractable(40.f, Open);
			Interactable.Offer(LOCTEXT("Take", "Take"), Take);

			ASSERT_THAT(IsTrue(Interaction.InteractWithFocus()));

			ASSERT_THAT(IsTrue(Interactable.GetInteractions().Num() == 1));
			ASSERT_THAT(IsTrue(Interactable.GetInteractions()[0] == Open));
		}

		TEST_METHOD(InteractingWithNothingFocusedIsNotAnnounced)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			int32 Announced = 0;
			int32 UsedBefore = INDEX_NONE;
			AVestigeTestInteractable& Interactable = MakeInteractable(500.f, Open);
			Interaction.OnInteracting.AddLambda(
				[&Announced, &UsedBefore, &Interactable]()
				{
					++Announced;
					UsedBefore = Interactable.GetInteractions().Num();
				});

			ASSERT_THAT(IsFalse(Interaction.InteractWithFocus()));
			ASSERT_THAT(AreEqual(Announced, 0));

			// Within reach it is announced once, before the thing is used.
			Interactable.SetActorLocation(FVector(40.f, 0.f, 0.f));
			ASSERT_THAT(IsTrue(Interaction.InteractWithFocus()));
			ASSERT_THAT(AreEqual(Announced, 1));
			ASSERT_THAT(AreEqual(UsedBefore, 0));
			ASSERT_THAT(IsTrue(Interactable.GetInteractions().Num() == 1));
		}

		/** How many times the interact key has said there is nothing there, since CountNothingThereReports. */
		int32 NothingThereReports = 0;

		void CountNothingThereReports()
		{
			UVestigeFeedbackSubsystem* Feedback = Spawner.GetWorld().GetSubsystem<UVestigeFeedbackSubsystem>();
			ASSERT_THAT(IsNotNull(Feedback));
			Feedback->OnFeedback.AddLambda(
				[this](const FVestigeFeedbackReport& Report)
				{
					NothingThereReports += Report.Tag == VestigeGameplayTags::Feedback_Interaction_NoTarget ? 1 : 0;
				});
		}

		TEST_METHOD(APressWithNothingThereSaysSoOncePerPress)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AVestigeTestInteractable& Interactable = MakeInteractable(500.f, Open);
			CountNothingThereReports();

			ASSERT_THAT(IsFalse(Interaction.InteractWithFocus()));
			ASSERT_THAT(AreEqual(NothingThereReports, 1));
			ASSERT_THAT(IsFalse(Interaction.InteractWithFocus()));
			ASSERT_THAT(AreEqual(NothingThereReports, 2));
			ASSERT_THAT(IsTrue(Interactable.GetInteractions().IsEmpty()));
		}

		TEST_METHOD(AnInteractableBehindDoesntSilenceAPressAtNothing)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			MakeInteractable(-40.f, Open);
			MakeInteractable(-70.f);
			CountNothingThereReports();

			ASSERT_THAT(IsFalse(Interaction.InteractWithFocus()));

			ASSERT_THAT(AreEqual(NothingThereReports, 1));
		}

		TEST_METHOD(APressAtAThingWithNothingToOfferIsSilent)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			MakeInteractable(40.f);
			CountNothingThereReports();

			ASSERT_THAT(IsFalse(Interaction.InteractWithFocus()));
			ASSERT_THAT(AreEqual(NothingThereReports, 0));

			// Turned away from it, the same press says there is nothing there.
			Interaction.GetOwner()->SetActorRotation(FRotator(0.f, 180.f, 0.f));
			ASSERT_THAT(IsFalse(Interaction.InteractWithFocus()));
			ASSERT_THAT(AreEqual(NothingThereReports, 1));
		}

		/** As on a field: inside a shape, whichever way the interactor faces counts as facing it. */
		TEST_METHOD(APressInsideAThingWithNothingToOfferIsSilent)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			MakeInteractable(5.f);
			CountNothingThereReports();

			for (const float Yaw : {0.f, 90.f, 180.f, 270.f})
			{
				Interaction.GetOwner()->SetActorRotation(FRotator(0.f, Yaw, 0.f));
				ASSERT_THAT(IsFalse(Interaction.InteractWithFocus()));
			}

			ASSERT_THAT(AreEqual(NothingThereReports, 0));
		}

		/** An interactable within reach with two options to step through. */
		AVestigeTestInteractable& MakeSteppable()
		{
			AVestigeTestInteractable& Interactable = MakeInteractable(40.f, Open);
			Interactable.Offer(FText::FromName(Take), Take);
			Interactable.SetStepText(LOCTEXT("Change", "Change"));
			return Interactable;
		}

		TEST_METHOD(StepFocusStepsTheFocusedInteractable)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AVestigeTestInteractable& Interactable = MakeSteppable();

			// No scan first: the step looks for itself, as interacting does.
			Interaction.StepFocus(1);
			Interaction.StepFocus(-1);

			ASSERT_THAT(IsTrue(Interactable.GetSteps() == TArray<int32>({1, -1})));
			// A step never does what the interact key does.
			ASSERT_THAT(IsTrue(Interactable.GetInteractions().IsEmpty()));
		}

		TEST_METHOD(StepFocusDoesNothingWithoutAStepText)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AVestigeTestInteractable& Interactable = MakeInteractable(40.f, Open);

			Interaction.StepFocus(1);

			ASSERT_THAT(IsTrue(Interactable.GetSteps().IsEmpty()));
		}

		TEST_METHOD(StepFocusWithNothingInRangeDoesNothing)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AVestigeTestInteractable& Interactable = MakeSteppable();
			Interactable.SetActorLocation(FVector(500.f, 0.f, 0.f));

			Interaction.StepFocus(1);

			ASSERT_THAT(IsTrue(Interactable.GetSteps().IsEmpty()));
		}

		TEST_METHOD(AStepBroadcastsTheNewOption)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			MakeSteppable();
			Interaction.Scan();
			int32 Changes = 0;
			Interaction.OnFocusChanged.AddLambda(
				[&Changes]()
				{
					++Changes;
				});

			Interaction.StepFocus(1);

			// At once, without waiting for the next scan.
			ASSERT_THAT(AreEqual(Changes, 1));
			ASSERT_THAT(IsTrue(Interaction.GetFocusedOption().Action == Take));
		}

		/** The prompt and the card are rebuilt when only the item or the step hint differs, as two offers of one name would. */
		TEST_METHOD(OptionsForDifferentItemsAreNotTheSame)
		{
			FVestigeInteractionOption First;
			First.Action = Open;
			First.Text = LOCTEXT("Buy", "Buy");
			FVestigeInteractionOption Second = First;
			ASSERT_THAT(IsTrue(First.IsSameAs(Second)));

			Second.ItemId = FPrimaryAssetId(FPrimaryAssetType(TEXT("VestigeItem")), TEXT("Test.Other"));
			ASSERT_THAT(IsFalse(First.IsSameAs(Second)));

			Second = First;
			Second.StepText = LOCTEXT("Change", "Change");
			ASSERT_THAT(IsFalse(First.IsSameAs(Second)));

			// The prompt drops its key for a reason, so it is rebuilt when only that differs.
			Second = First;
			Second.bIsReason = true;
			ASSERT_THAT(IsFalse(First.IsSameAs(Second)));
		}

		/** The bindings themselves: R (next) steps forward and Q (previous) steps back. */
		TEST_METHOD(TheStepActionsStepForwardAndBack)
		{
			UClass* CharacterClass =
				LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
			ASSERT_THAT(IsNotNull(CharacterClass));
			AVestigePlayerCharacter& Character = Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), CharacterClass);
			UEnhancedInputComponent* Input = NewObject<UEnhancedInputComponent>(&Character);
			Character.SetupPlayerInputComponentForTests(*Input);
			const UVestigeInputConfig* Config = Character.GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Config));
			AVestigeTestInteractable& Interactable = MakeSteppable();
			Interactable.SetActorLocation(Character.GetActorLocation() + FVector(40.f, 0.f, 0.f));
			Interactable.Offer(LOCTEXT("Third", "Third"), Take);
			Interactable.SetStepText(LOCTEXT("Change", "Change"));

			for (const FGameplayTag& Tag : {VestigeGameplayTags::Input_StepNext.GetTag(), VestigeGameplayTags::Input_StepNext.GetTag(),
					 VestigeGameplayTags::Input_StepPrevious.GetTag()})
			{
				const UInputAction* Action = Config->FindNativeInputActionForTag(Tag, true);
				ASSERT_THAT(IsNotNull(Action));
				for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : Input->GetActionEventBindings())
				{
					if (Binding->GetAction() == Action)
					{
						Binding->Execute(FInputActionInstance());
					}
				}
			}

			ASSERT_THAT(IsTrue(Interactable.GetSteps() == TArray<int32>({1, 1, -1})));
		}

		TEST_METHOD(TheInteractKeyGoesThroughThePlayersAbility)
		{
			// The game's Blueprints, so the test also fails if DA_AbilitySet_Player doesn't grant the interact ability.
			UClass* PlayerStateClass =
				LoadClass<AVestigePlayerState>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerState.BP_PlayerState_C"));
			UClass* CharacterClass =
				LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
			ASSERT_THAT(IsNotNull(PlayerStateClass));
			ASSERT_THAT(IsNotNull(CharacterClass));
			AVestigePlayerState& PlayerState = Spawner.SpawnActor<AVestigePlayerState>(FActorSpawnParameters(), PlayerStateClass);
			AVestigePlayerCharacter& Character = Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), CharacterClass);
			Character.SetPlayerState(&PlayerState);
			UVestigeInteractionComponent* Interaction = Character.FindComponentByClass<UVestigeInteractionComponent>();
			ASSERT_THAT(IsNotNull(Interaction));
			AVestigeTestInteractable& Interactable = MakeInteractable(0.f, Open);
			Interactable.SetActorLocation(Character.GetActorLocation() + FVector(40.f, 0.f, 0.f));

			Interaction->Interact();

			ASSERT_THAT(IsTrue(Interactable.GetInteractions().Num() == 1));
		}

		TEST_METHOD(TheBedSleepsAnActorWithARestComponent)
		{
			Spawner.InitializeGameSubsystems();
			const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			Spawner.SpawnActor<AVestigeGameMode>().DispatchBeginPlay();
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AActor& Interactor = *Interaction.GetOwner();
			UVestigeRestComponent* Rest = NewObject<UVestigeRestComponent>(&Interactor);
			Rest->RegisterComponent();
			Interactor.DispatchBeginPlay();
			Spawner.SpawnActor<AVestigeBed>().SetActorLocation(FVector(100.f, 0.f, 0.f));

			Interaction.Scan();
			ASSERT_THAT(IsTrue(Interaction.GetFocusedOption().Action == AVestigeBed::SleepAction));
			ASSERT_THAT(IsTrue(Interaction.InteractWithFocus()));

			ASSERT_THAT(IsTrue(Clock->GetCurrentDay() == 2));
		}

		/** An interactable out of the way, offering Action at Location. */
		AVestigeTestInteractable& MakeInteractableAt(const FVector& Location, FName Action)
		{
			AVestigeTestInteractable& Interactable = MakeInteractable(60.f);
			Interactable.Offer(FText::FromName(Action), Action, Location);
			return Interactable;
		}

		TEST_METHOD(OnlyAnOptionInFrontCanBeFocused)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			const float Angle = FMath::DegreesToRadians(60.f);
			MakeInteractableAt(FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * 50.f, Open);

			Interaction.Scan();

			ASSERT_THAT(IsNull(Interaction.GetFocusedActor()));
		}

		TEST_METHOD(AmongFacedOptionsTheNearerWins)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			const float Wide = FMath::DegreesToRadians(40.f);
			const float Narrow = FMath::DegreesToRadians(5.f);
			AVestigeTestInteractable& Nearer = MakeInteractableAt(FVector(FMath::Cos(Wide), FMath::Sin(Wide), 0.f) * 40.f, Open);
			MakeInteractableAt(FVector(FMath::Cos(Narrow), FMath::Sin(Narrow), 0.f) * 80.f, Take);

			Interaction.Scan();

			ASSERT_THAT(IsTrue(Interaction.GetFocusedActor() == &Nearer));
		}

		TEST_METHOD(AnOptionWithoutALocationIsFacedOnlyWhenTheFacingRayHitsItsShape)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AVestigeTestInteractable& Beside = MakeInteractable(0.f, Open);
			Beside.SetActorLocation(FVector(0.f, 50.f, 0.f));

			Interaction.Scan();
			ASSERT_THAT(IsNull(Interaction.GetFocusedActor()));

			Interaction.GetOwner()->SetActorRotation(FRotator(0.f, 90.f, 0.f));
			Interaction.Scan();
			ASSERT_THAT(IsTrue(Interaction.GetFocusedActor() == &Beside));
		}

		TEST_METHOD(AnOptionsLocationIsUsedForItsAngle)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AVestigeTestInteractable& Behind = MakeInteractable(-50.f);
			Behind.Offer(FText::FromName(Open), Open, FVector(50.f, 0.f, 0.f));

			Interaction.Scan();

			ASSERT_THAT(IsTrue(Interaction.GetFocusedActor() == &Behind));
		}

		TEST_METHOD(TheFacingDelegateIsUsedOverTheActorsRotation)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AVestigeTestInteractable& Beside = MakeInteractable(0.f, Open);
			Beside.SetActorLocation(FVector(0.f, 50.f, 0.f));
			Interaction.FacingDirection.BindLambda(
				[]()
				{
					return FVector(0.f, 1.f, 0.f);
				});

			Interaction.Scan();

			ASSERT_THAT(IsTrue(Interaction.GetFocusedActor() == &Beside));
		}

		/** From one ripe tile to the next: the place is kept current, and only the listeners that need it hear of it. */
		TEST_METHOD(AMovedLocationBroadcastsOnlyFocusMoved)
		{
			UVestigeInteractionComponent& Interaction = MakeInteractor();
			AVestigeTestInteractable& Interactable = MakeInteractableAt(FVector(40.f, 0.f, 0.f), Open);
			int32 Changes = 0;
			int32 Moves = 0;
			Interaction.OnFocusChanged.AddLambda(
				[&Changes]()
				{
					++Changes;
				});
			Interaction.OnFocusMoved.AddLambda(
				[&Moves]()
				{
					++Moves;
				});
			Interaction.Scan();
			Interaction.Scan();
			// A new focus is a change, not a move, and a focus that stays put is neither.
			ASSERT_THAT(AreEqual(Changes, 1));
			ASSERT_THAT(AreEqual(Moves, 0));

			Interactable.MoveOffersTo(FVector(60.f, 10.f, 0.f));
			Interaction.Scan();

			ASSERT_THAT(AreEqual(Changes, 1));
			ASSERT_THAT(AreEqual(Moves, 1));
			ASSERT_THAT(IsTrue(Interaction.GetFocusedOption().Location.Equals(FVector(60.f, 10.f, 0.f))));

			// Losing the focus is a change only.
			Interactable.SetActorLocation(FVector(500.f, 0.f, 0.f));
			Interaction.Scan();
			ASSERT_THAT(AreEqual(Changes, 2));
			ASSERT_THAT(AreEqual(Moves, 1));
		}

		TEST_METHOD(TheBedOffersNothingToAnActorThatCantSleep)
		{
			AVestigeBed& Bed = Spawner.SpawnActor<AVestigeBed>();
			AActor& Visitor = Spawner.SpawnActor<AActor>();
			TArray<FVestigeInteractionOption> Options;

			IVestigeInteractable::Execute_GetInteractionOptions(&Bed, &Visitor, Options);

			ASSERT_THAT(IsTrue(Options.IsEmpty()));
		}

		TEST_METHOD(TheBedBlueprintHasItsMesh)
		{
			UClass* BedClass = LoadClass<AVestigeBed>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_Bed.BP_Bed_C"));
			ASSERT_THAT(IsNotNull(BedClass));
			AVestigeBed& Bed = Spawner.SpawnActor<AVestigeBed>(FActorSpawnParameters(), BedClass);

			const UStaticMeshComponent* Mesh = Bed.FindComponentByClass<UStaticMeshComponent>();
			ASSERT_THAT(IsNotNull(Mesh));
			ASSERT_THAT(IsNotNull(Mesh->GetStaticMesh().Get()));
			ASSERT_THAT(AreEqual(Mesh->GetStaticMesh()->GetPathName(), FString(TEXT("/Game/Vestige/Meshes/SM_Bed.SM_Bed"))));
			ASSERT_THAT(IsTrue(Mesh->GetRelativeScale3D().Equals(FVector::OneVector)));
			ASSERT_THAT(IsTrue(Mesh->GetRelativeLocation().Equals(FVector::ZeroVector)));

			const UBoxComponent* Volume = Bed.FindComponentByClass<UBoxComponent>();
			ASSERT_THAT(IsNotNull(Volume));
			const FBox MeshBox = Mesh->Bounds.GetBox();
			const FBox VolumeBox = Volume->Bounds.GetBox();
			ASSERT_THAT(IsTrue(VolumeBox.IsInsideOrOn(MeshBox.Min)));
			ASSERT_THAT(IsTrue(VolumeBox.IsInsideOrOn(MeshBox.Max)));
		}
	};
}

#undef LOCTEXT_NAMESPACE

#endif
