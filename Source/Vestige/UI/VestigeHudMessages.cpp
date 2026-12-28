// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeHudMessages.h"

#include "UI/VestigeFade.h"

void FVestigeHudMessages::Add(const FVestigeHudMessage& Message, int32 MaxMessages)
{
	while (!Messages.IsEmpty() && Messages.Num() >= MaxMessages)
	{
		Messages.RemoveAt(FindFirstToExpire());
	}
	Messages.Add(Message);
}

bool FVestigeHudMessages::RemoveExpired(double Now)
{
	const int32 Removed = Messages.RemoveAll(
		[Now](const FVestigeHudMessage& Message)
		{
			return Now >= Message.GetEndTime();
		});
	return Removed > 0;
}

TOptional<double> FVestigeHudMessages::GetSecondsUntilNextExpiry(double Now) const
{
	const int32 First = FindFirstToExpire();
	if (First == INDEX_NONE)
	{
		return {};
	}
	return FMath::Max(0.0, Messages[First].GetEndTime() - Now);
}

int32 FVestigeHudMessages::FindFirstToExpire() const
{
	int32 First = INDEX_NONE;
	for (int32 Index = 0; Index < Messages.Num(); ++Index)
	{
		// Only an earlier end replaces the one found, so the oldest of several that end together is kept.
		if (First == INDEX_NONE || Messages[Index].GetEndTime() < Messages[First].GetEndTime())
		{
			First = Index;
		}
	}
	return First;
}

float FVestigeHudMessages::GetOpacity(double StartTime, double Now, double Lifetime)
{
	using namespace VestigeHudMessageFade;
	return VestigeUI::GetFadeOpacity(Now - StartTime, Lifetime, FadeInSeconds, FadeOutSeconds);
}
