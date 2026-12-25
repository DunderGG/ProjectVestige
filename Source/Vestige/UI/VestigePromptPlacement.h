// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"

/**
 * The arithmetic of where the focus prompt stands (Systems.md, section 7, the mark on what F would use), as plain functions so tests
 * need no camera. UVestigeFocusMarkerComponent supplies the bounds and the projected points.
 */
namespace VestigePromptPlacement
{
	/** How high a prompt stands over a thing, in cm. */
	struct FHeights
	{
		/** A thing taller than this is tall. */
		double TallThing = 0.0;

		/** Over a tall thing, the prompt stands this far above the thing's base. */
		double OverTallThingsBase = 0.0;

		/** Over any other thing, the prompt stands this far above the thing's top. */
		double OverLowThingsTop = 0.0;
	};

	/** The place in the world where the middle of the prompt's lower edge stands, over a thing with these world bounds. */
	FVector GetAnchor(const FBox& Bounds, const FHeights& Heights);

	/** The projected points a prompt can stand at, each unset when it can't be projected (it is behind the camera). */
	struct FScreenPoints
	{
		/** The middle of the thing, which says whether it is in view. */
		TOptional<FVector2D> Center;

		/** The prompt's place over the thing. */
		TOptional<FVector2D> Anchor;

		/** The top of the farmer's head, where the prompt stands while the thing is out of view. */
		TOptional<FVector2D> Head;
	};

	/**
	 * The point on a screen of ScreenSize the prompt stands at: over the thing while the thing's middle is on the screen, else over
	 * the farmer's head, else the middle of the screen.
	 */
	FVector2D ChoosePoint(const FScreenPoints& Points, const FVector2D& ScreenSize);

	/**
	 * The top left corner of a prompt of PromptSize whose lower edge stands centred on Point, moved so the whole prompt is inside
	 * Area. In a direction in which the prompt is larger than Area, it is centred on it.
	 */
	FVector2D GetTopLeft(const FVector2D& Point, const FVector2D& PromptSize, const FBox2D& Area);
}
