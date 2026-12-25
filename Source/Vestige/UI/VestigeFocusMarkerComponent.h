// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "UI/VestigeIdleRotation.h"
#include "VestigeFocusMarkerComponent.generated.h"

class APawn;
class UAbilitySystemComponent;
class UCameraComponent;
class UMaterialInterface;
class UMeshComponent;
class UVestigeFocusPromptWidget;
class UVestigeHudWidget;
class UVestigeInteractionComponent;
struct FGameplayTag;

/**
 * Owns the mark on what the interact key would use, for the HUD it is on (Systems.md, section 7): whether it shows, the outline round
 * the thing and where its key prompt stands. It shows while the followed pawn's interaction component has a focus, nothing holds the
 * screen and no tool is in use, all learned from events, and Refresh is the one place that decides. The prompt's words are the
 * HUD's, its look the widget's.
 * The outline is custom depth on the thing's meshes and one post-process material on the pawn's camera, whose weight is the fade
 * (Systems.md, section 15). It ticks only while the mark shows or its outline fades: the prompt follows the camera, which changes
 * with no event, so each frame projects the thing's place again, after the camera's update.
 */
UCLASS()
class UVestigeFocusMarkerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UVestigeFocusMarkerComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Gives the marker the prompt it shows, the HUD widget that knows the screen's free area, and the player's ability system, whose
	 * Vestige.State.UsingTool hides the mark. Once, when the HUD has its widget; the pawn can be followed before or after.
	 */
	void Start(UVestigeFocusPromptWidget* InPrompt, UVestigeHudWidget* InHudWidget, UAbilitySystemComponent* InAbilitySystem);

	/** Marks what Pawn's interaction component focuses from now on; nullptr follows nothing. */
	void Follow(APawn* Pawn);

	/** Hides the mark while a talk, a screen or pause holds the screen, until the last hold ends. */
	void SetHold(EVestigeIdleHold Hold, bool bHeld);

	/** Whether something is marked now. */
	bool IsMarking() const { return MarkedActor.IsValid(); }

#if WITH_DEV_AUTOMATION_TESTS
	/** The place in the world the prompt stands at over the marked thing; a test world has no viewport to show it on. */
	FVector GetPromptAnchorForTests() const
	{
		return MarkedActor.IsValid() ? MarkedActor->GetActorTransform().TransformPositionNoScale(LocalAnchor) : FVector::ZeroVector;
	}
#endif

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Decides whether the mark shows, and on what. Every event ends here. */
	void Refresh();

	/** Outlines the marked actor, unless its option is about a place on it; leaves an outline that lost its mark to fade out. */
	void RefreshOutline();

	/** Switches custom depth on for the outlined actor's visible meshes and off for the ones that went, and only for those. */
	void SwitchOutlinedMeshes();

	/** Takes the outline away at once. */
	void ClearOutline();

	/** Moves the outline's strength toward shown or gone, and takes it away when it has faded out. */
	void UpdateFade(float DeltaTime);

	/** Gives the outline's material this weight on the followed pawn's camera; at 0 it is removed, so its pass costs nothing. */
	void SetFade(float NewFade);

	/** Bound to the ability system's event for Vestige.State.UsingTool. */
	void RefreshForToolUse(const FGameplayTag Tag, int32 NewCount);

	/** Whether the interact key would use the focus now and the player can see it. */
	bool ShouldMark() const;

	/** Works out where the prompt stands over the marked actor, or over the place of the option it offers, relative to the actor. */
	void UpdateAnchor();

	/** Moves the prompt to its place on the screen for this frame's camera. */
	void PlacePrompt() const;

	/** Draws the outline round what renders custom depth. Without one, only the prompt shows. */
	UPROPERTY(EditDefaultsOnly, Category = "Outline")
	TObjectPtr<UMaterialInterface> OutlineMaterial;

	/** How long the outline takes to fade in or out, in seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "Outline", meta = (ClampMin = 0))
	float FadeSeconds = 0.1f;

	/** A thing taller than this, in cm, gets its prompt at TallPromptHeight; a lower one just over its top. */
	UPROPERTY(EditDefaultsOnly, Category = "Prompt", meta = (ClampMin = 0))
	float TallThingHeight = 120.f;

	/** How far above a tall thing's base the prompt's lower edge stands, in cm: clear of the farmer's head. */
	UPROPERTY(EditDefaultsOnly, Category = "Prompt", meta = (ClampMin = 0))
	float TallPromptHeight = 200.f;

	/** How far above a low thing's top the prompt's lower edge stands, in cm. */
	UPROPERTY(EditDefaultsOnly, Category = "Prompt", meta = (ClampMin = 0))
	float LowPromptGap = 15.f;

	/** How far above an option's own place (a tile) the prompt's lower edge stands, in cm: 15 above the tallest ripe crop (53). */
	UPROPERTY(EditDefaultsOnly, Category = "Prompt", meta = (ClampMin = 0))
	float LocationPromptHeight = 68.f;

	TWeakObjectPtr<UVestigeFocusPromptWidget> Prompt;
	TWeakObjectPtr<UVestigeHudWidget> HudWidget;
	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
	TWeakObjectPtr<APawn> FollowedPawn;
	TWeakObjectPtr<UVestigeInteractionComponent> Interaction;
	TWeakObjectPtr<UCameraComponent> Camera;

	/** The marked interactable, or none while the mark is hidden. */
	TWeakObjectPtr<AActor> MarkedActor;

	/** The marked thing's middle and the prompt's place over it, relative to the marked actor, so they move with it. */
	FVector LocalCenter = FVector::ZeroVector;
	FVector LocalAnchor = FVector::ZeroVector;

	/** The actor with the outline: the marked one, or the last one while its outline fades out. */
	TWeakObjectPtr<AActor> OutlinedActor;

	/** The meshes this component switched custom depth on for, and so the only ones it switches off. */
	TArray<TWeakObjectPtr<UMeshComponent>> OutlinedMeshes;

	/** How strong the outline is, from 0 (gone) to 1. */
	float Fade = 0.f;

	EVestigeIdleHold Holds = EVestigeIdleHold::None;
};
