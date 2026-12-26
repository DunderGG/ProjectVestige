// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "UObject/Interface.h"
#include "VestigeInteractable.generated.h"

namespace VestigeInteraction
{
	/**
	 * The object channel only interactables use, named Interactable in Config/DefaultEngine.ini. Nothing else responds to
	 * it, so a query for it finds interactables and nothing else.
	 */
	constexpr ECollisionChannel ObjectChannel = ECC_GameTraceChannel1;

	/** The collision profile of the shape that marks where an interactable can be used from: object type Interactable, queries only. */
	const FName CollisionProfile(TEXT("VestigeInteractable"));
}

/** One thing the player can do with an interactable now, as its prompt shows it. */
USTRUCT(BlueprintType)
struct FVestigeInteractionOption
{
	GENERATED_BODY()

	/** What doing it is called, as the prompt's verb: "Sleep". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FText Text;

	/** A name the interactable chooses to tell its own options apart when one is chosen. The player never sees it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FName Action;

	/** The item the option is about, whose icon the target card shows. Empty for an option about no item. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FPrimaryAssetId ItemId;

	/** What stepping to another offer is called in the prompt's hint: "Change". Empty when there is nothing to step through. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FText StepText;

	/**
	 * Whether Text is a reason why the option can't be done now rather than something to do: "Can holds clean water: use it
	 * first". The prompt then shows it without the interact key. Interacting still reaches the interactable, which answers.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bIsReason = false;

	/**
	 * Whether Location is set: the option is somewhere else than its actor's location (a tile of a large actor). The player
	 * must face that location to be offered it. Without one, the player must face the actor's interaction shape.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bHasLocation = false;

	/** Where in the world the option is, when bHasLocation is set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (EditCondition = "bHasLocation"))
	FVector Location = FVector::ZeroVector;

	/** Whether Other is the same option with the same texts, item and bIsReason, so a prompt and a card showing this one needn't change. */
	bool IsSameAs(const FVestigeInteractionOption& Other) const;
};

UINTERFACE(Blueprintable)
class UVestigeInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything the player can use: a bed, a shipping bin, a water source, a robot (Systems.md, section 7). An actor that
 * implements it also needs a shape with the VestigeInteractable collision profile, which marks where it can be used from.
 * The interactable owns what using it does; the player only asks.
 * Call these through the Execute_ functions (IVestigeInteractable::Execute_Interact), which also reach Blueprint
 * implementations, and test for the interface with Implements<UVestigeInteractable>().
 */
class IVestigeInteractable
{
	GENERATED_BODY()

public:
	/** Optional, inexpensive player-facing information for the focused target. Empty fields use the HUD fallback. */
	UFUNCTION(BlueprintNativeEvent, Category = "Interaction")
	void GetTargetCardInfo(AActor* Interactor, const FVestigeInteractionOption& Option, FText& OutName, FText& OutDetails) const;
	virtual void GetTargetCardInfo_Implementation(
		AActor* Interactor, const FVestigeInteractionOption& Option, FText& OutName, FText& OutDetails) const;

	/**
	 * Extension point: what Interactor can do with this now, the likeliest first. Until the player can choose, interacting
	 * uses the first option. No options means there is nothing to do, and this isn't offered. Asked five times a second
	 * while the player is near, so it must be cheap and change nothing.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Interaction")
	void GetInteractionOptions(AActor* Interactor, TArray<FVestigeInteractionOption>& OutOptions) const;

	/** Extension point: Interactor does Option, one of the options this offered. */
	UFUNCTION(BlueprintNativeEvent, Category = "Interaction")
	void Interact(AActor* Interactor, const FVestigeInteractionOption& Option);

	/**
	 * Extension point: Interactor steps this to its next (Direction 1) or previous (-1) offer. Asked only while the option it offers
	 * has a StepText. The interactable owns the list, its order and wrapping, and changes the option it offers. Free and instant;
	 * never does what Interact does. Does nothing by default.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Interaction")
	void Step(AActor* Interactor, int32 Direction);
	virtual void Step_Implementation(AActor* Interactor, int32 Direction);
};
