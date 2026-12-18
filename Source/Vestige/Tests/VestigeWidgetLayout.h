// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeZoneData.h"
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Rendering/DrawElements.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeHudWidget.h"
#include "Widgets/SVirtualWindow.h"

/**
 * Measures where a widget's parts land without a screen, for tests of layout relations (no overlap, inside the screen).
 * The widget is put in a virtual window of the viewport's size in layout units, laid out and painted twice so wrapped
 * text settles, and the rectangles are read back. Painting only builds draw lists, so it works under -nullrhi.
 */
namespace VestigeWidgetLayout
{
	/** A view the compass can show: the player's screen position and the viewport width. The HUD supplies the frame's width. */
	constexpr float CompassTestPlayerScreenX = 960.f;
	constexpr float CompassTestViewportWidth = 1920.f;

	/**
	 * Builds Hud's Slate widget and gives its compass the first zone and a view, so the compass starts loading its panorama.
	 * Returns the zone, or nullptr when the catalog or a zone is missing. The compass is shown once it turns HitTestInvisible,
	 * which the caller waits for. Needs Spawner.InitializeGameSubsystems() on World's spawner first.
	 */
	inline const UVestigeZoneData* BringUpCompass(UVestigeHudWidget& Hud, UWorld& World)
	{
		Hud.TakeWidget();
		const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&World);
		UVestigeCompassWidget* Compass = Cast<UVestigeCompassWidget>(Hud.GetWidgetFromName(TEXT("Compass")));
		TArray<const UVestigeContentData*> Definitions;
		if (!Catalog || !Compass)
		{
			return nullptr;
		}
		Catalog->FindAll(UVestigeZoneData::AssetType, Definitions);
		const UVestigeZoneData* Zone = Definitions.IsEmpty() ? nullptr : Cast<UVestigeZoneData>(Definitions[0]);
		if (!Zone)
		{
			return nullptr;
		}
		Compass->SetZone(Zone);
		Hud.SetCompassView(Zone->GetNorthYaw(), CompassTestPlayerScreenX, CompassTestViewportWidth);
		Compass->SetAvailable(true);
		return Zone;
	}

	/**
	 * Lays Window out and paints it again, and reads the parts' rectangles as ArrangeInWindow does. For a test that changes
	 * something between two layouts in the same window, as the game does: wrapped text remembers the width it last had.
	 */
	inline TMap<const UWidget*, FSlateRect> ArrangeAgain(const TSharedRef<SVirtualWindow>& Window, TConstArrayView<const UWidget*> Parts)
	{
		// A second pass lets text that wrapped in the first one change the desired sizes.
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			Window->SlatePrepass(1.f);
			FSlateWindowElementList DrawElements(Window);
			Window->PaintWindow(FApp::GetCurrentTime(), FApp::GetDeltaTime(), DrawElements, FWidgetStyle(), true);
		}

		// Painting leaves each widget its geometry in window space, which with no window offset or DPI scale is layout units.
		TMap<const UWidget*, FSlateRect> Rects;
		for (const UWidget* Part : Parts)
		{
			const TSharedPtr<SWidget> Cached = Part ? Part->GetCachedWidget() : nullptr;
			if (!Cached.IsValid() || !Cached->GetVisibility().IsVisible())
			{
				continue;
			}
			const FGeometry& Geometry = Cached->GetPaintSpaceGeometry();
			if (Geometry.GetLocalSize().X > 0.f && Geometry.GetLocalSize().Y > 0.f)
			{
				Rects.Add(Part, Geometry.GetLayoutBoundingRect());
			}
		}
		return Rects;
	}

	/**
	 * The rectangle, in layout units from the window's top-left corner, that each part of Root takes in a window of WindowSize.
	 * A part that is not bound, not yet built or not arranged (collapsed) has no entry. Needs a Slate application, which the editor
	 * suite has.
	 * Give it a widget that has not been painted at another size: a part laid out off screen or under a collapsed parent is not
	 * painted again, and would keep the rectangle of the earlier size.
	 */
	inline TMap<const UWidget*, FSlateRect> ArrangeInWindow(
		UUserWidget& Root, const FVector2D& WindowSize, TConstArrayView<const UWidget*> Parts)
	{
		const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(WindowSize);
		Window->SetContent(Root.TakeWidget());
		Window->Resize(WindowSize);
		return ArrangeAgain(Window, Parts);
	}
}

#endif // WITH_DEV_AUTOMATION_TESTS
