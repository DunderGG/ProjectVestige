// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeFocusMarkerComponent.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Camera/CameraComponent.h"
#include "Components/MeshComponent.h"
#include "Core/VestigeLog.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "Materials/MaterialInterface.h"
#include "UI/VestigeFocusPromptWidget.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigePromptPlacement.h"

namespace VestigeFocusMarker
{
	/** Room for an actor's meshes without an allocation; the spring, the actor with the most, has 12. */
	using FMeshes = TArray<UMeshComponent*, TInlineAllocator<16>>;

	/**
	 * Every mesh the player sees of Actor and its child actors. A hidden mesh, such as an invisible blocking shape, and a component
	 * without a mesh count for nothing.
	 */
	FMeshes GetVisibleMeshes(const AActor& Actor)
	{
		FMeshes Meshes;
		constexpr bool bIncludeFromChildActors = true;
		Actor.ForEachComponent<UMeshComponent>(bIncludeFromChildActors,
			[&Meshes](UMeshComponent* Mesh)
			{
				if (Mesh->ShouldRender() && Mesh->GetNumMaterials() > 0)
				{
					Meshes.Add(Mesh);
				}
			});
		return Meshes;
	}

	/** The world bounds of every mesh the player sees of Actor. Not valid when there are none. */
	FBox GetVisibleMeshBounds(const AActor& Actor)
	{
		FBox Bounds(ForceInit);
		for (const UMeshComponent* Mesh : GetVisibleMeshes(Actor))
		{
			Bounds += Mesh->Bounds.GetBox();
		}
		return Bounds;
	}

	/** Where Location is on the player's screen, in pixels, or unset when it is behind the camera. */
	TOptional<FVector2D> Project(const APlayerController& Player, const FVector& Location)
	{
		FVector2D ScreenPosition;
		constexpr bool bPlayerViewportRelative = true;
		if (!Player.ProjectWorldLocationToScreen(Location, ScreenPosition, bPlayerViewportRelative))
		{
			return TOptional<FVector2D>();
		}
		return ScreenPosition;
	}
}

UVestigeFocusMarkerComponent::UVestigeFocusMarkerComponent()
{
	// The prompt follows the camera, which the world updates before PostUpdateWork. Enabled only while the mark shows or fades.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UVestigeFocusMarkerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Follow(nullptr);
	if (UAbilitySystemComponent* CurrentAbilitySystem = AbilitySystem.Get())
	{
		CurrentAbilitySystem->RegisterGameplayTagEvent(VestigeGameplayTags::State_UsingTool).RemoveAll(this);
	}
	AbilitySystem.Reset();
	Super::EndPlay(EndPlayReason);
}

void UVestigeFocusMarkerComponent::Start(
	UVestigeFocusPromptWidget* InPrompt, UVestigeHudWidget* InHudWidget, UAbilitySystemComponent* InAbilitySystem)
{
	Prompt = InPrompt;
	HudWidget = InHudWidget;
	AbilitySystem = InAbilitySystem;
	if (!OutlineMaterial)
	{
		VESTIGE_LOG(this, LogVestige, Warning,
			"The focus marker has no outline material, so what the interact key would use gets only its prompt. Set it on BP_HUD.");
	}
	if (InAbilitySystem)
	{
		InAbilitySystem->RegisterGameplayTagEvent(VestigeGameplayTags::State_UsingTool)
			.AddUObject(this, &UVestigeFocusMarkerComponent::RefreshForToolUse);
	}
	// The pawn may have been followed, and its focus found, before there was a prompt to show.
	Refresh();
}

void UVestigeFocusMarkerComponent::Follow(APawn* Pawn)
{
	if (UVestigeInteractionComponent* OldInteraction = Interaction.Get())
	{
		OldInteraction->OnFocusChanged.RemoveAll(this);
		OldInteraction->OnFocusMoved.RemoveAll(this);
	}
	// The outline's material is on the old pawn's camera, so it can't fade there.
	ClearOutline();
	FollowedPawn = Pawn;
	Camera = Pawn ? Pawn->FindComponentByClass<UCameraComponent>() : nullptr;
	Interaction = Pawn ? Pawn->FindComponentByClass<UVestigeInteractionComponent>() : nullptr;
	if (UVestigeInteractionComponent* NewInteraction = Interaction.Get())
	{
		NewInteraction->OnFocusChanged.AddUObject(this, &UVestigeFocusMarkerComponent::Refresh);
		NewInteraction->OnFocusMoved.AddUObject(this, &UVestigeFocusMarkerComponent::Refresh);
	}
	Refresh();
}

void UVestigeFocusMarkerComponent::SetHold(EVestigeIdleHold Hold, bool bHeld)
{
	if (bHeld)
	{
		EnumAddFlags(Holds, Hold);
	}
	else
	{
		EnumRemoveFlags(Holds, Hold);
	}
	Refresh();
}

void UVestigeFocusMarkerComponent::RefreshForToolUse(const FGameplayTag, int32)
{
	Refresh();
}

bool UVestigeFocusMarkerComponent::ShouldMark() const
{
	const UVestigeInteractionComponent* CurrentInteraction = Interaction.Get();
	if (!CurrentInteraction || !CurrentInteraction->GetFocusedActor() || Holds != EVestigeIdleHold::None)
	{
		return false;
	}
	// The same tag blocks the interact ability, so the mark is hidden whenever the key would do nothing.
	const UAbilitySystemComponent* CurrentAbilitySystem = AbilitySystem.Get();
	return !CurrentAbilitySystem || !CurrentAbilitySystem->HasMatchingGameplayTag(VestigeGameplayTags::State_UsingTool);
}

void UVestigeFocusMarkerComponent::Refresh()
{
	const bool bMark = ShouldMark();
	MarkedActor = bMark ? Interaction->GetFocusedActor() : nullptr;
	RefreshOutline();
	SetComponentTickEnabled(bMark || OutlinedActor.IsValid());
	if (bMark)
	{
		UpdateAnchor();
		PlacePrompt();
	}
	if (UVestigeFocusPromptWidget* CurrentPrompt = Prompt.Get())
	{
		CurrentPrompt->SetShown(bMark);
	}
}

void UVestigeFocusMarkerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (MarkedActor.IsStale() || OutlinedActor.IsStale())
	{
		// The marked actor was destroyed, which the interaction component only notices at its next scan.
		Refresh();
		return;
	}
	UpdateFade(DeltaTime);
	if (MarkedActor.IsValid())
	{
		PlacePrompt();
	}
}

void UVestigeFocusMarkerComponent::RefreshOutline()
{
	AActor* Marked = MarkedActor.Get();
	if (!Marked && OutlinedActor.IsValid() && Holds == EVestigeIdleHold::None)
	{
		// The focus was lost or a tool is in use: the tick fades the outline out. A talk or a screen takes it away at once.
		return;
	}
	// An option with a location is about a place on a larger actor (a tile), which has a frame of its own.
	const bool bOutline = Marked && OutlineMaterial && Camera.IsValid() && !Interaction->GetFocusedOption().bHasLocation;
	if (!bOutline || OutlinedActor != Marked)
	{
		// Only one thing is outlined at a time: the last one's goes at once and the new one fades in.
		ClearOutline();
	}
	if (bOutline)
	{
		OutlinedActor = Marked;
		SwitchOutlinedMeshes();
	}
}

void UVestigeFocusMarkerComponent::SwitchOutlinedMeshes()
{
	const VestigeFocusMarker::FMeshes Meshes = VestigeFocusMarker::GetVisibleMeshes(*OutlinedActor);
	for (int32 Index = OutlinedMeshes.Num() - 1; Index >= 0; --Index)
	{
		UMeshComponent* Mesh = OutlinedMeshes[Index].Get();
		if (!Meshes.Contains(Mesh))
		{
			if (Mesh)
			{
				Mesh->SetRenderCustomDepth(false);
			}
			OutlinedMeshes.RemoveAtSwap(Index);
		}
	}
	for (UMeshComponent* Mesh : Meshes)
	{
		// One that renders custom depth already is in the list from before, or is someone else's to switch.
		if (!Mesh->bRenderCustomDepth)
		{
			Mesh->SetRenderCustomDepth(true);
			OutlinedMeshes.Add(Mesh);
		}
	}
}

void UVestigeFocusMarkerComponent::ClearOutline()
{
	for (const TWeakObjectPtr<UMeshComponent>& OutlinedMesh : OutlinedMeshes)
	{
		if (UMeshComponent* Mesh = OutlinedMesh.Get())
		{
			Mesh->SetRenderCustomDepth(false);
		}
	}
	OutlinedMeshes.Reset();
	OutlinedActor.Reset();
	SetFade(0.f);
}

void UVestigeFocusMarkerComponent::UpdateFade(float DeltaTime)
{
	if (!OutlinedActor.IsValid())
	{
		return;
	}
	const bool bShown = OutlinedActor == MarkedActor;
	const float Step = FadeSeconds > 0.f ? DeltaTime / FadeSeconds : 1.f;
	const float NewFade = FMath::Clamp(Fade + (bShown ? Step : -Step), 0.f, 1.f);
	if (!bShown && NewFade <= 0.f)
	{
		ClearOutline();
		SetComponentTickEnabled(IsMarking());
	}
	else if (NewFade != Fade)
	{
		SetFade(NewFade);
	}
}

void UVestigeFocusMarkerComponent::SetFade(float NewFade)
{
	Fade = NewFade;
	UCameraComponent* CurrentCamera = Camera.Get();
	if (!CurrentCamera || !OutlineMaterial)
	{
		return;
	}
	if (Fade > 0.f)
	{
		CurrentCamera->AddOrUpdateBlendable(OutlineMaterial.Get(), Fade);
	}
	else
	{
		CurrentCamera->RemoveBlendable(OutlineMaterial.Get());
	}
}

void UVestigeFocusMarkerComponent::UpdateAnchor()
{
	const AActor& Marked = *MarkedActor;
	const FVestigeInteractionOption& Option = Interaction->GetFocusedOption();
	const FBox Bounds = Option.bHasLocation ? FBox(ForceInit) : VestigeFocusMarker::GetVisibleMeshBounds(Marked);

	FVector Center;
	FVector Anchor;
	if (Bounds.IsValid)
	{
		Center = Bounds.GetCenter();
		Anchor = VestigePromptPlacement::GetAnchor(Bounds, {TallThingHeight, TallPromptHeight, LowPromptGap});
	}
	else
	{
		// A place on a larger actor (a tile), or an actor the player sees no mesh of.
		Center = Option.bHasLocation ? Option.Location : Marked.GetActorLocation();
		Anchor = Center + FVector::UpVector * LocationPromptHeight;
	}
	const FTransform& ActorTransform = Marked.GetActorTransform();
	LocalCenter = ActorTransform.InverseTransformPositionNoScale(Center);
	LocalAnchor = ActorTransform.InverseTransformPositionNoScale(Anchor);
}

void UVestigeFocusMarkerComponent::PlacePrompt() const
{
	const AHUD* Hud = Cast<AHUD>(GetOwner());
	const APlayerController* Player = Hud ? Hud->PlayerOwner.Get() : nullptr;
	const APawn* Pawn = FollowedPawn.Get();
	const UVestigeHudWidget* CurrentHudWidget = HudWidget.Get();
	UVestigeFocusPromptWidget* CurrentPrompt = Prompt.Get();
	if (!Player || !Pawn || !CurrentHudWidget || !CurrentPrompt)
	{
		return;
	}
	int32 ViewportWidth = 0;
	int32 ViewportHeight = 0;
	Player->GetViewportSize(ViewportWidth, ViewportHeight);
	const float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
	if (ViewportWidth <= 0 || ViewportHeight <= 0 || ViewportScale <= 0.f)
	{
		return;
	}

	const FTransform& MarkedTransform = MarkedActor->GetActorTransform();
	VestigePromptPlacement::FScreenPoints Points;
	Points.Center = VestigeFocusMarker::Project(*Player, MarkedTransform.TransformPositionNoScale(LocalCenter));
	Points.Anchor = VestigeFocusMarker::Project(*Player, MarkedTransform.TransformPositionNoScale(LocalAnchor));
	Points.Head = VestigeFocusMarker::Project(*Player, Pawn->GetActorLocation() + FVector::UpVector * Pawn->GetSimpleCollisionHalfHeight());

	// The points are in pixels, and the area, the prompt's size and its place in layout units.
	const FVector2D ScreenSize(ViewportWidth, ViewportHeight);
	const FVector2D Point = VestigePromptPlacement::ChoosePoint(Points, ScreenSize) / ViewportScale;
	const FBox2D Area = CurrentHudWidget->GetPromptArea(ScreenSize / ViewportScale);
	const FVector2D TopLeft = VestigePromptPlacement::GetTopLeft(Point, CurrentPrompt->GetDesiredSize(), Area);

	// On whole pixels, so the text stays sharp and doesn't shimmer while the camera moves.
	const FVector2D Pixels = TopLeft * ViewportScale;
	CurrentPrompt->Place(FVector2D(FMath::RoundToDouble(Pixels.X), FMath::RoundToDouble(Pixels.Y)) / ViewportScale);
}
