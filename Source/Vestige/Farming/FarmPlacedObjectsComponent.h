// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FarmPlacedObjectsComponent.generated.h"

class UFarmField;
class UStaticMeshComponent;
class UVestigeContentCatalog;

/** Shows the placed objects of the farm grid's current field. */
UCLASS(ClassGroup = (Farming))
class UFarmPlacedObjectsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFarmPlacedObjectsComponent();

	/** Shared by the visible body and the confirmation probe. */
	static const FName BlockingProfile;

	void ShowField(UFarmField& InField);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void StopShowingField();
	void ClearMeshes();
	void RebuildMeshes();
	void ShowPlacement(const FIntPoint& Coordinates);

	TWeakObjectPtr<UFarmField> Field;
	TWeakObjectPtr<UVestigeContentCatalog> Catalog;

	UPROPERTY()
	TMap<FIntPoint, TObjectPtr<UStaticMeshComponent>> PlacedMeshes;
};
