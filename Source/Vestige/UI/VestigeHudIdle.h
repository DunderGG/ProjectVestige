// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

/** The current idle note and the next position in each authored pool. */
struct FVestigeHudIdle
{
	void Initialize(const TArray<FText>& InTips, const TArray<FText>& InLore);
	bool IsEmpty() const;
	FText GetCurrentText() const;
	void Advance();

private:
	TArray<FText> Tips;
	TArray<FText> Lore;
	int32 TipIndex = 0;
	int32 LoreIndex = 0;
	bool bShowingTip = true;
};
