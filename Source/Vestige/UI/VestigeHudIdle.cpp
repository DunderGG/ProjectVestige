// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeHudIdle.h"

void FVestigeHudIdle::Initialize(const TArray<FText>& InTips, const TArray<FText>& InLore)
{
	Tips = InTips;
	Lore = InLore;
	TipIndex = 0;
	LoreIndex = 0;
	bShowingTip = !Tips.IsEmpty();
}

bool FVestigeHudIdle::IsEmpty() const
{
	return Tips.IsEmpty() && Lore.IsEmpty();
}

FText FVestigeHudIdle::GetCurrentText() const
{
	if (IsEmpty())
	{
		return FText::GetEmpty();
	}
	return bShowingTip ? Tips[TipIndex] : Lore[LoreIndex];
}

void FVestigeHudIdle::Advance()
{
	if (IsEmpty())
	{
		return;
	}
	if (bShowingTip)
	{
		TipIndex = (TipIndex + 1) % Tips.Num();
		bShowingTip = Lore.IsEmpty();
	}
	else
	{
		LoreIndex = (LoreIndex + 1) % Lore.Num();
		bShowingTip = !Tips.IsEmpty();
	}
}
