// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeFocusMarkerComponent.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/MeshComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "UI/VestigeFocusPromptWidget.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigePromptPlacement.h"

namespace VestigeFocusMarker
{
	/**
	 * The world bounds of every mesh the player sees of Actor and its child actors. A hidden mesh, such as an invisible blocking shape,
	 * and a component without a mesh count for nothing. Not valid when there are none.
	 */
	FBox GetVisibleMeshBounds(const AActor& Actor)
	{
		FBox Bounds(ForceInit);
		constexpr bool bIncludeFromChildActors = true;
		Actor.ForEachComponent<UMeshComponent>(bIncludeFromChildActors,
			[&Bounds](const UMeshComponent* Mesh)
			{
				if (Mesh->ShouldRender() && Mesh->GetNumMaterials() > 0)
				{
					Bounds += Mesh->Bounds.GetBox();
				}
			});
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
	// The prompt follows the camera, which the world updates before PostUpdateWork. Enabled only while the mark shows.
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
	FollowedPawn = Pawn;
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
	SetComponentTickEnabled(bMark);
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
	if (!MarkedActor.IsValid())
	{
		// The marked actor was destroyed, which the interaction component only notices at its next scan.
		Refresh();
		return;
	}
	PlacePrompt();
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
