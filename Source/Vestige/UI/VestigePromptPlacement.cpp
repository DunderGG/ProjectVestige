// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigePromptPlacement.h"

namespace VestigePromptPlacement
{
	namespace
	{
		bool IsOnScreen(const TOptional<FVector2D>& Point, const FVector2D& ScreenSize)
		{
			return Point.IsSet() && Point->X >= 0.0 && Point->Y >= 0.0 && Point->X <= ScreenSize.X && Point->Y <= ScreenSize.Y;
		}

		/** Start, moved so Size from it on stays between Min and Max, or centred between them when it doesn't fit. */
		double FitBetween(double Start, double Size, double Min, double Max)
		{
			if (Size > Max - Min)
			{
				return (Min + Max - Size) / 2.0;
			}
			return FMath::Clamp(Start, Min, Max - Size);
		}
	}

	FVector GetAnchor(const FBox& Bounds, const FHeights& Heights)
	{
		const FVector Center = Bounds.GetCenter();
		const bool bIsTall = Bounds.Max.Z - Bounds.Min.Z > Heights.TallThing;
		const double Height = bIsTall ? Bounds.Min.Z + Heights.OverTallThingsBase : Bounds.Max.Z + Heights.OverLowThingsTop;
		return FVector(Center.X, Center.Y, Height);
	}

	FVector2D ChoosePoint(const FScreenPoints& Points, const FVector2D& ScreenSize)
	{
		if (IsOnScreen(Points.Center, ScreenSize) && Points.Anchor.IsSet())
		{
			return Points.Anchor.GetValue();
		}
		return Points.Head.Get(ScreenSize / 2.0);
	}

	FVector2D GetTopLeft(const FVector2D& Point, const FVector2D& PromptSize, const FBox2D& Area)
	{
		return FVector2D(FitBetween(Point.X - PromptSize.X / 2.0, PromptSize.X, Area.Min.X, Area.Max.X),
			FitBetween(Point.Y - PromptSize.Y, PromptSize.Y, Area.Min.Y, Area.Max.Y));
	}
}
