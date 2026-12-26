// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Interaction/VestigeInteractable.h"

void IVestigeInteractable::GetTargetCardInfo_Implementation(
	AActor* Interactor, const FVestigeInteractionOption& Option, FText& OutName, FText& OutDetails) const
{
}

void IVestigeInteractable::Step_Implementation(AActor* Interactor, int32 Direction)
{
}

bool FVestigeInteractionOption::IsSameAs(const FVestigeInteractionOption& Other) const
{
	// Compares the shown strings rather than the texts' identity, because an interactable builds a new FText for each scan.
	return Action == Other.Action && ItemId == Other.ItemId && bIsReason == Other.bIsReason
		&& Text.ToString().Equals(Other.Text.ToString(), ESearchCase::CaseSensitive)
		&& StepText.ToString().Equals(Other.StepText.ToString(), ESearchCase::CaseSensitive);
}
