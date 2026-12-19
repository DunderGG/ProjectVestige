// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/VestigeInteractable.h"
#include "FarmWell.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * The farm's well: the place the player draws clean water from. It offers "Fill can (N left)" to anyone carrying a water
 * container and fills the first can that can take clean water from the farm's store (UFarmWaterSubsystem), replacing dirty
 * water when needed and reporting the outcome.
 * BP_Well (Content/Vestige/Blueprints) is the one placed in levels and sets the mesh, which this class doesn't have.
 * Systems.md, section 24.
 */
UCLASS(Blueprintable)
class AFarmWell : public AActor, public IVestigeInteractable
{
	GENERATED_BODY()

public:
	AFarmWell();

	/** The action name of the well's one option. */
	static const FName FillAction;

	virtual void GetInteractionOptions_Implementation(AActor* Interactor, TArray<FVestigeInteractionOption>& OutOptions) const override;
	virtual void GetTargetCardInfo_Implementation(
		AActor* Interactor, const FVestigeInteractionOption& Option, FText& OutName, FText& OutDetails) const override;
	virtual void Interact_Implementation(AActor* Interactor, const FVestigeInteractionOption& Option) override;

private:
	/** The well itself, which the player walks around. No mesh in C++: BP_Well sets SM_Well. */
	UPROPERTY(VisibleAnywhere, Category = "Interaction")
	TObjectPtr<UStaticMeshComponent> WellMesh;

	/**
	 * Where the well can be used from: a box a little bigger than its ring, on the interactables' collision channel. Sized so
	 * the farmer standing against the ring, who can't climb it, always has the box in front of him (Systems.md, section 24).
	 */
	UPROPERTY(VisibleAnywhere, Category = "Interaction")
	TObjectPtr<UBoxComponent> InteractionVolume;

	/** The name the target card shows. Editable per placed well. */
	UPROPERTY(EditAnywhere, Category = "Interaction", meta = (AllowPrivateAccess = "true"))
	FText DisplayName;

	/** Cached prompt for the current supply and whether this fill replaces dirty water. */
	const FText& GetFillText(int32 Left, bool bReplacesDirtyWater) const;

	mutable int32 CachedLeft = INDEX_NONE;
	mutable bool bCachedReplacesDirtyWater = false;
	mutable FText CachedFillText;
};
