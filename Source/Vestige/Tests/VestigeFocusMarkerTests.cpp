// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Components/ChildActorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CQTest.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/Pawn.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "Materials/MaterialInterface.h"
#include "Player/VestigeKeyHints.h"
#include "Tests/VestigeTestInteractable.h"
#include "UI/VestigeFocusMarkerComponent.h"
#include "UI/VestigeFocusPromptWidget.h"
#include "UI/VestigeHudWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeFocusMarkerTests
{
	/**
	 * Whether the mark shows, what is outlined and what its prompt stands over. A test world has no viewport, so where the prompt
	 * lands on the screen is Vestige.Smoke's and Vestige.PromptPlacement's. The outline is read as the renderer is told it: custom
	 * depth on meshes, and the material's weight on the camera.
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
		UMaterialInterface* Outline = nullptr;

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
			Outline = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vestige/Materials/MI_FocusOutline.MI_FocusOutline"));
			ASSERT_THAT(IsNotNull(Outline));
			SetOutlineMaterial(Outline);
			Pawn = &MakePawn();
			Interaction = Pawn->FindComponentByClass<UVestigeInteractionComponent>();
		}

		/** BP_HUD sets it on the real marker; the property has no setter. */
		void SetOutlineMaterial(UMaterialInterface* Material)
		{
			const FObjectProperty* Property =
				FindFProperty<FObjectProperty>(UVestigeFocusMarkerComponent::StaticClass(), TEXT("OutlineMaterial"));
			check(Property);
			Property->SetObjectPropertyValue_InContainer(Marker, Material);
		}

		/** The designers' fade time is theirs to tune; a test of the fade sets its own. */
		void SetFadeSeconds(float Seconds)
		{
			const FFloatProperty* Property =
				FindFProperty<FFloatProperty>(UVestigeFocusMarkerComponent::StaticClass(), TEXT("FadeSeconds"));
			check(Property);
			Property->SetPropertyValue_InContainer(Marker, Seconds);
		}

		void Tick(float DeltaTime) { Marker->TickComponent(DeltaTime, LEVELTICK_All, &Marker->PrimaryComponentTick); }

		/** Longer than any fade. */
		void FinishFade() { Tick(1.f); }

		/** The outline material's weight on the pawn's camera, or -1 when the camera doesn't have it. */
		float GetOutlineWeight() const
		{
			const UCameraComponent* Camera = Pawn->FindComponentByClass<UCameraComponent>();
			for (const FWeightedBlendable& Blendable : Camera->PostProcessSettings.WeightedBlendables.Array)
			{
				if (Blendable.Object == Outline)
				{
					return Blendable.Weight;
				}
			}
			return -1.f;
		}

		void StartMarker()
		{
			Marker->Start(Prompt, HudWidget, AbilitySystem);
			Marker->Follow(Pawn);
		}

		/** A pawn at the origin facing along X, with a camera and an interaction component that looks only when a test scans. */
		APawn& MakePawn()
		{
			APawn& NewPawn = Spawner.SpawnActor<APawn>();
			USceneComponent* Root = NewObject<USceneComponent>(&NewPawn);
			NewPawn.SetRootComponent(Root);
			Root->RegisterComponent();
			NewObject<UCameraComponent>(&NewPawn)->RegisterComponent();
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
			FinishFade();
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
			const UStaticMeshComponent& Mesh = AddMesh(MakeThing(), FVector::ZeroVector, 0.5f);
			Interaction->Scan();
			FinishFade();

			Marker->SetHold(EVestigeIdleHold::Talk, true);
			Marker->SetHold(EVestigeIdleHold::Pause, true);
			ExpectMark(false, TEXT("held"));
			// At once, without the fade.
			ASSERT_THAT(IsFalse(Mesh.bRenderCustomDepth));
			ASSERT_THAT(IsNear(-1.f, GetOutlineWeight(), 0.001f));
			Marker->SetHold(EVestigeIdleHold::Talk, false);
			ExpectMark(false, TEXT("with one hold left"));
			Marker->SetHold(EVestigeIdleHold::Pause, false);
			ExpectMark(true, TEXT("with no hold"));
			ASSERT_THAT(IsTrue(Mesh.bRenderCustomDepth));
		}

		TEST_METHOD(AToolUseHidesTheMark)
		{
			StartMarker();
			const UStaticMeshComponent& Mesh = AddMesh(MakeThing(), FVector::ZeroVector, 0.5f);
			Interaction->Scan();
			FinishFade();

			AbilitySystem->AddLooseGameplayTag(VestigeGameplayTags::State_UsingTool);
			// The prompt goes at once, the outline fades.
			ASSERT_THAT(IsFalse(Marker->IsMarking() || IsPromptShown()));
			ASSERT_THAT(IsTrue(Mesh.bRenderCustomDepth));
			FinishFade();
			ExpectMark(false, TEXT("during a tool use"));
			ASSERT_THAT(IsFalse(Mesh.bRenderCustomDepth));
			AbilitySystem->RemoveLooseGameplayTag(VestigeGameplayTags::State_UsingTool);
			ExpectMark(true, TEXT("after it"));
		}

		TEST_METHOD(AnotherPawnClearsTheMark)
		{
			StartMarker();
			AVestigeTestInteractable& Thing = MakeThing();
			const UStaticMeshComponent& Mesh = AddMesh(Thing, FVector::ZeroVector, 0.5f);
			Interaction->Scan();
			FinishFade();
			APawn& Other = MakePawn();
			Other.SetActorLocation(FVector(1000.f, 0.f, 0.f));

			Marker->Follow(&Other);
			ExpectMark(false, TEXT("following another pawn"));
			ASSERT_THAT(IsFalse(Mesh.bRenderCustomDepth));
			// The old pawn's camera.
			ASSERT_THAT(IsNear(-1.f, GetOutlineWeight(), 0.001f));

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
			AddMesh(Thing, FVector::ZeroVector, 0.5f);
			Interaction->Scan();
			FinishFade();

			Thing.Destroy();
			Tick(0.f);

			ExpectMark(false, TEXT("with the thing destroyed"));
			ASSERT_THAT(IsNear(-1.f, GetOutlineWeight(), 0.001f));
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
			UStaticMeshComponent& Hidden = AddMesh(Thing, FVector(0.f, 200.f, 300.f), 3.f);
			Hidden.SetVisibility(false);
			const UStaticMeshComponent& Empty = AddMesh(Thing, FVector(0.f, -200.f, 400.f), 1.f, false);
			Thing.SetActorLocation(FVector(40.f, 0.f, 0.f));
			Interaction->Scan();

			ASSERT_THAT(IsTrue(Marker->IsMarking()));
			ASSERT_THAT(IsTrue(Marker->GetPromptAnchorForTests().Equals(Anchor, 0.1)));
			ASSERT_THAT(IsTrue(Seen.bRenderCustomDepth));
			ASSERT_THAT(IsFalse(Hidden.bRenderCustomDepth || Empty.bRenderCustomDepth));
		}

		/** A ripe tile: the prompt stands over the option's place, not the actor, and goes on to the next tile with it. */
		TEST_METHOD(AnOptionWithALocationGetsAPromptAndNoOutline)
		{
			StartMarker();
			AVestigeTestInteractable& Field = Spawner.SpawnActor<AVestigeTestInteractable>();
			const UStaticMeshComponent& Mesh = AddMesh(Field, FVector(0.f, 0.f, 300.f), 1.f);
			const FVector Tile(40.f, 10.f, 0.f);
			Field.Offer(FText::FromString(TEXT("Harvest")), TEXT("Harvest"), Tile);
			Interaction->Scan();

			ASSERT_THAT(IsTrue(IsPromptShown()));
			ASSERT_THAT(IsFalse(Mesh.bRenderCustomDepth));
			ASSERT_THAT(IsNear(-1.f, GetOutlineWeight(), 0.001f));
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

		TEST_METHOD(EveryMeshOfTheFocusedActorIsOutlined)
		{
			StartMarker();
			AVestigeTestInteractable& Thing = MakeThing();
			const UStaticMeshComponent& Body = AddMesh(Thing, FVector::ZeroVector, 0.5f);
			const UStaticMeshComponent& Top = AddMesh(Thing, FVector(0.f, 0.f, 50.f), 0.2f);
			UChildActorComponent* ChildComponent = NewObject<UChildActorComponent>(&Thing);
			ChildComponent->SetupAttachment(Thing.GetRootComponent());
			ChildComponent->SetChildActorClass(AStaticMeshActor::StaticClass());
			ChildComponent->RegisterComponent();
			const AStaticMeshActor* Child = Cast<AStaticMeshActor>(ChildComponent->GetChildActor());
			ASSERT_THAT(IsNotNull(Child));
			UStaticMeshComponent& ChildMesh = *Child->GetStaticMeshComponent();
			ChildMesh.SetMobility(EComponentMobility::Movable);
			ChildMesh.SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));

			Interaction->Scan();

			ASSERT_THAT(IsTrue(Body.bRenderCustomDepth && Top.bRenderCustomDepth && ChildMesh.bRenderCustomDepth));
		}

		/** A step at a dispenser: the same thing offers something else and shows another plant. */
		TEST_METHOD(SteppingKeepsTheOutline)
		{
			constexpr float TestFadeSeconds = 0.4f;
			SetFadeSeconds(TestFadeSeconds);
			StartMarker();
			AVestigeTestInteractable& Thing = MakeThing();
			const UStaticMeshComponent& Cabinet = AddMesh(Thing, FVector::ZeroVector, 0.5f);
			UStaticMeshComponent& Plant = AddMesh(Thing, FVector(0.f, 0.f, 50.f), 0.2f);
			Interaction->Scan();
			Tick(TestFadeSeconds / 2.f);
			const float Weight = GetOutlineWeight();
			ASSERT_THAT(IsTrue(Weight > 0.f && Weight < 1.f));

			Plant.SetVisibility(false);
			const UStaticMeshComponent& NewPlant = AddMesh(Thing, FVector(0.f, 0.f, 60.f), 0.2f);
			Thing.ClearOffers();
			Thing.Offer(FText::FromString(TEXT("Buy")), TEXT("Buy"));
			Interaction->Scan();

			ASSERT_THAT(IsTrue(Cabinet.bRenderCustomDepth && NewPlant.bRenderCustomDepth));
			ASSERT_THAT(IsFalse(Plant.bRenderCustomDepth));
			// The fade goes on from where it was.
			ASSERT_THAT(IsNear(Weight, GetOutlineWeight(), 0.001f));

			// The cabinet is still the marker's to switch off.
			Thing.SetActorLocation(FVector(500.f, 0.f, 0.f));
			Interaction->Scan();
			FinishFade();
			ASSERT_THAT(IsFalse(Cabinet.bRenderCustomDepth || NewPlant.bRenderCustomDepth));
		}

		TEST_METHOD(OnlyOneThingIsOutlined)
		{
			StartMarker();
			AVestigeTestInteractable& First = MakeThing();
			const UStaticMeshComponent& FirstMesh = AddMesh(First, FVector::ZeroVector, 0.5f);
			Interaction->Scan();
			FinishFade();

			AVestigeTestInteractable& Second = MakeThing();
			const UStaticMeshComponent& SecondMesh = AddMesh(Second, FVector::ZeroVector, 0.5f);
			First.SetActorLocation(FVector(500.f, 0.f, 0.f));
			Interaction->Scan();

			ASSERT_THAT(IsFalse(FirstMesh.bRenderCustomDepth));
			ASSERT_THAT(IsTrue(SecondMesh.bRenderCustomDepth));
			// The new one fades in from nothing.
			ASSERT_THAT(IsNear(-1.f, GetOutlineWeight(), 0.001f));
		}

		TEST_METHOD(CustomDepthSetElsewhereIsLeftAlone)
		{
			StartMarker();
			AVestigeTestInteractable& Thing = MakeThing();
			UStaticMeshComponent& Theirs = AddMesh(Thing, FVector::ZeroVector, 0.5f);
			Theirs.SetRenderCustomDepth(true);
			const UStaticMeshComponent& Ours = AddMesh(Thing, FVector(0.f, 0.f, 50.f), 0.2f);
			Interaction->Scan();

			Thing.SetActorLocation(FVector(500.f, 0.f, 0.f));
			Interaction->Scan();
			FinishFade();

			ASSERT_THAT(IsTrue(Theirs.bRenderCustomDepth));
			ASSERT_THAT(IsFalse(Ours.bRenderCustomDepth));
		}

		/** In over the fade time, out the same way, and then neither the pass nor the tick is left running. */
		TEST_METHOD(TheFadeEndsAndRemovesTheBlendable)
		{
			constexpr float TestFadeSeconds = 0.4f;
			SetFadeSeconds(TestFadeSeconds);
			StartMarker();
			AVestigeTestInteractable& Thing = MakeThing();
			const UStaticMeshComponent& Mesh = AddMesh(Thing, FVector::ZeroVector, 0.5f);
			Interaction->Scan();
			Tick(TestFadeSeconds / 2.f);
			ASSERT_THAT(IsNear(0.5f, GetOutlineWeight(), 0.001f));
			Tick(TestFadeSeconds);
			ASSERT_THAT(IsNear(1.f, GetOutlineWeight(), 0.001f));

			Thing.SetActorLocation(FVector(500.f, 0.f, 0.f));
			Interaction->Scan();
			Tick(TestFadeSeconds / 2.f);
			ASSERT_THAT(IsNear(0.5f, GetOutlineWeight(), 0.001f));
			ASSERT_THAT(IsTrue(Mesh.bRenderCustomDepth && Marker->IsComponentTickEnabled()));
			Tick(TestFadeSeconds);

			ASSERT_THAT(IsNear(-1.f, GetOutlineWeight(), 0.001f));
			ASSERT_THAT(IsFalse(Mesh.bRenderCustomDepth));
			ASSERT_THAT(IsFalse(Marker->IsComponentTickEnabled()));
		}

		TEST_METHOD(WithoutAMaterialThePromptStillShows)
		{
			SetOutlineMaterial(nullptr);
			StartMarker();
			const UStaticMeshComponent& Mesh = AddMesh(MakeThing(), FVector::ZeroVector, 0.5f);

			Interaction->Scan();

			ExpectMark(true, TEXT("with a focus"));
			ASSERT_THAT(IsFalse(Mesh.bRenderCustomDepth));
		}
	};
}

#endif
