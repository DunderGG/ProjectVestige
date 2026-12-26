// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/VestigeInteractable.h"
#include "FarmDirtyWaterSource.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** Placeable source of unlimited dirty water. The Blueprint supplies the source's appearance. */
UCLASS(Blueprintable)
class AFarmDirtyWaterSource : public AActor, public IVestigeInteractable
{
	GENERATED_BODY()

public:
	AFarmDirtyWaterSource();

	/** The action name of the source's fill option. */
	static const FName FillAction;

	virtual void GetInteractionOptions_Implementation(AActor* Interactor, TArray<FVestigeInteractionOption>& OutOptions) const override;
	virtual void GetTargetCardInfo_Implementation(
		AActor* Interactor, const FVestigeInteractionOption& Option, FText& OutName, FText& OutDetails) const override;
	virtual void Interact_Implementation(AActor* Interactor, const FVestigeInteractionOption& Option) override;

private:
	/** The solid basin that the farmer walks around. */
	UPROPERTY(VisibleAnywhere, Category = "Interaction")
	TObjectPtr<UStaticMeshComponent> SourceMesh;

	/** The query box around the basin, sized for the interaction scan. */
	UPROPERTY(VisibleAnywhere, Category = "Interaction")
	TObjectPtr<UBoxComponent> InteractionVolume;

	/** The name the target card shows. Editable per placed source. */
	UPROPERTY(EditAnywhere, Category = "Interaction", meta = (AllowPrivateAccess = "true"))
	FText DisplayName;
};
