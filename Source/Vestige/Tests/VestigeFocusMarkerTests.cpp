// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/StaticMeshComponent.h"
#include "CQTest.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "Player/VestigeKeyHints.h"
#include "Tests/VestigeTestInteractable.h"
#include "UI/VestigeFocusMarkerComponent.h"
#include "UI/VestigeFocusPromptWidget.h"
#include "UI/VestigeHudWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeFocusMarkerTests
{
	/**
	 * Whether the mark shows and what its prompt stands over. A test world has no viewport, so where the prompt lands on the
	 * screen is Vestige.Smoke's and Vestige.PromptPlacement's.
	 */
	TEST_CLASS(FocusMarker, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeFocusMarkerComponent* Marker = nullptr;
		UVestigeFocusPromptWidget* Prompt = nullptr;
		UVestigeHudWidget* HudWidget = nullptr;
		UAbilitySystemComponent* AbilitySystem = nullptr;
		APawn* Pawn = nullptr;
		UVestigeInteractionComponent* Interaction = nullptr;

		BEFORE_EACH()
		{
			UClass* PromptClass = LoadClass<UVestigeFocusPromptWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_FocusPrompt.WBP_FocusPrompt_C"));
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(PromptClass));
			ASSERT_THAT(IsNotNull(HudClass));
			Prompt = CreateWidget<UVestigeFocusPromptWidget>(&Spawner.GetWorld(), PromptClass);
			HudWidget = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsTrue(Prompt && HudWidget));
			Prompt->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Open"))}, {});

			AActor& Player = Spawner.SpawnActor<AActor>();
			AbilitySystem = NewObject<UAbilitySystemComponent>(&Player);
			AbilitySystem->RegisterComponent();
			AbilitySystem->InitAbilityActorInfo(&Player, &Player);
			Marker = NewObject<UVestigeFocusMarkerComponent>(&Spawner.SpawnActor<AActor>());
			Marker->RegisterComponent();
			Pawn = &MakePawn();
			Interaction = Pawn->FindComponentByClass<UVestigeInteractionComponent>();
		}

		void StartMarker()
		{
			Marker->Start(Prompt, HudWidget, AbilitySystem);
			Marker->Follow(Pawn);
		}

		/** A pawn at the origin facing along X, with an interaction component that looks only when a test scans. */
		APawn& MakePawn()
		{
			APawn& NewPawn = Spawner.SpawnActor<APawn>();
			USceneComponent* Root = NewObject<USceneComponent>(&NewPawn);
			NewPawn.SetRootComponent(Root);
			Root->RegisterComponent();
			NewObject<UVestigeInteractionComponent>(&NewPawn)->RegisterComponent();
			return NewPawn;
		}

		/** An interactable within reach in front of the pawn. */
		AVestigeTestInteractable& MakeThing()
		{
			AVestigeTestInteractable& Thing = Spawner.SpawnActor<AVestigeTestInteractable>();
			Thing.SetActorLocation(FVector(40.f, 0.f, 0.f));
			Thing.Offer(FText::FromString(TEXT("Open")), TEXT("Open"));
			return Thing;
		}

		/** A cube of the engine's 100 cm one, scaled, at Offset from Actor, with no collision; without Shape it has no mesh. */
		UStaticMeshComponent& AddMesh(AActor& Actor, const FVector& Offset, float Scale, bool bShape = true)
		{
			UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(&Actor);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			if (bShape)
			{
				Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			}
			Mesh->SetupAttachment(Actor.GetRootComponent());
			Mesh->SetRelativeLocation(Offset);
			Mesh->SetRelativeScale3D(FVector(Scale));
			Mesh->RegisterComponent();
			return *Mesh;
		}

		bool IsPromptShown() const { return Prompt->GetVisibility() == ESlateVisibility::HitTestInvisible; }

		/** Marked, with the prompt up and the tick that follows the camera on; or none of the three. */
		void ExpectMark(bool bMarked, const TCHAR* When)
		{
			ASSERT_THAT(IsTrue(Marker->IsMarking() == bMarked, When));
			ASSERT_THAT(IsTrue(IsPromptShown() == bMarked, When));
			ASSERT_THAT(IsTrue(Marker->IsComponentTickEnabled() == bMarked, When));
		}

		TEST_METHOD(TheMarkShowsAndTicksOnlyWhileSomethingIsFocused)
		{
			StartMarker();
			ExpectMark(false, TEXT("with nothing in reach"));

			AVestigeTestInteractable& Thing = MakeThing();
			Interaction->Scan();
			ExpectMark(true, TEXT("with a focus"));

			Thing.SetActorLocation(FVector(500.f, 0.f, 0.f));
			Interaction->Scan();
			ExpectMark(false, TEXT("after walking away"));
		}

		/** The HUD follows the pawn before it has its widgets. */
		TEST_METHOD(AFocusFoundBeforeTheMarkerStartsIsMarkedAtStart)
		{
			MakeThing();
			Marker->Follow(Pawn);
			Interaction->Scan();

			Marker->Start(Prompt, HudWidget, AbilitySystem);

			ExpectMark(true, TEXT("at start"));
		}

		TEST_METHOD(AHoldHidesTheMarkUntilTheLastOneEnds)
		{
			StartMarker();
			MakeThing();
			Interaction->Scan();

			Marker->SetHold(EVestigeIdleHold::Talk, true);
			Marker->SetHold(EVestigeIdleHold::Pause, true);
			ExpectMark(false, TEXT("held"));
			Marker->SetHold(EVestigeIdleHold::Talk, false);
			ExpectMark(false, TEXT("with one hold left"));
			Marker->SetHold(EVestigeIdleHold::Pause, false);
			ExpectMark(true, TEXT("with no hold"));
		}

		TEST_METHOD(AToolUseHidesTheMark)
		{
			StartMarker();
			MakeThing();
			Interaction->Scan();

			AbilitySystem->AddLooseGameplayTag(VestigeGameplayTags::State_UsingTool);
			ExpectMark(false, TEXT("during a tool use"));
			AbilitySystem->RemoveLooseGameplayTag(VestigeGameplayTags::State_UsingTool);
			ExpectMark(true, TEXT("after it"));
		}

		TEST_METHOD(AnotherPawnClearsTheMark)
		{
			StartMarker();
			AVestigeTestInteractable& Thing = MakeThing();
			Interaction->Scan();
			APawn& Other = MakePawn();
			Other.SetActorLocation(FVector(1000.f, 0.f, 0.f));

			Marker->Follow(&Other);
			ExpectMark(false, TEXT("following another pawn"));

			// The old pawn's focus no longer counts.
			Thing.SetActorLocation(FVector(500.f, 0.f, 0.f));
			Interaction->Scan();
			Thing.SetActorLocation(FVector(40.f, 0.f, 0.f));
			Interaction->Scan();
			ExpectMark(false, TEXT("after the old pawn focused again"));
		}

		/** The interaction component only notices at its next scan, so the marker's tick must. */
		TEST_METHOD(ADestroyedThingLosesItsMark)
		{
			StartMarker();
			AVestigeTestInteractable& Thing = MakeThing();
			Interaction->Scan();

			Thing.Destroy();
			Marker->TickComponent(0.f, LEVELTICK_All, &Marker->PrimaryComponentTick);

			ExpectMark(false, TEXT("with the thing destroyed"));
		}

		TEST_METHOD(AHiddenMeshCountsForNothing)
		{
			StartMarker();
			AVestigeTestInteractable& Thing = MakeThing();
			const UStaticMeshComponent& Seen = AddMesh(Thing, FVector::ZeroVector, 0.5f);
			Interaction->Scan();
			const FVector Anchor = Marker->GetPromptAnchorForTests();
			// Over what the player sees.
			ASSERT_THAT(IsTrue(Anchor.Z > Seen.Bounds.GetBox().Max.Z));
			ASSERT_THAT(IsNear(Seen.Bounds.Origin.X, Anchor.X, 0.1));

			// A large invisible blocking shape to one side and above, and a mesh component without a mesh.
			Thing.SetActorLocation(FVector(500.f, 0.f, 0.f));
			Interaction->Scan();
			AddMesh(Thing, FVector(0.f, 200.f, 300.f), 3.f).SetVisibility(false);
			AddMesh(Thing, FVector(0.f, -200.f, 400.f), 1.f, false);
			Thing.SetActorLocation(FVector(40.f, 0.f, 0.f));
			Interaction->Scan();

			ASSERT_THAT(IsTrue(Marker->IsMarking()));
			ASSERT_THAT(IsTrue(Marker->GetPromptAnchorForTests().Equals(Anchor, 0.1)));
		}

		/** A ripe tile: the prompt stands over the option's place, not the actor, and goes on to the next tile with it. */
		TEST_METHOD(AnOptionWithALocationGetsThePromptOverThatPlace)
		{
			StartMarker();
			AVestigeTestInteractable& Field = Spawner.SpawnActor<AVestigeTestInteractable>();
			AddMesh(Field, FVector(0.f, 0.f, 300.f), 1.f);
			const FVector Tile(40.f, 10.f, 0.f);
			Field.Offer(FText::FromString(TEXT("Harvest")), TEXT("Harvest"), Tile);
			Interaction->Scan();

			FVector Anchor = Marker->GetPromptAnchorForTests();
			ASSERT_THAT(IsNear(Tile.X, Anchor.X, 0.1));
			ASSERT_THAT(IsNear(Tile.Y, Anchor.Y, 0.1));
			ASSERT_THAT(IsTrue(Anchor.Z > Tile.Z && Anchor.Z < Tile.Z + 150.0));

			const FVector NextTile(60.f, -10.f, 0.f);
			Field.MoveOffersTo(NextTile);
			Interaction->Scan();

			Anchor = Marker->GetPromptAnchorForTests();
			ASSERT_THAT(IsNear(NextTile.X, Anchor.X, 0.1));
			ASSERT_THAT(IsNear(NextTile.Y, Anchor.Y, 0.1));
		}
	};
}

#endif
