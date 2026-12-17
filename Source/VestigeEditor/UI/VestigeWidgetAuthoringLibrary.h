// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "VestigeWidgetAuthoringLibrary.generated.h"

class UWidget;
class UPanelWidget;
class UWidgetBlueprint;

/** Editor-only access to the Widget Blueprint operation that registers named widgets. */
UCLASS()
class UVestigeWidgetAuthoringLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Creates and registers a named widget under Parent. Returns null and logs the reason on failure. */
	UFUNCTION(BlueprintCallable, Category = "Widget Authoring")
	static UWidget* AddNamedWidget(UWidgetBlueprint* Blueprint, TSubclassOf<UWidget> WidgetClass, FName WidgetName, UWidget* Parent);

	/** Wraps the current widget-tree root in a named panel, or returns that wrapper when already present. */
	UFUNCTION(BlueprintCallable, Category = "Widget Authoring")
	static UPanelWidget* WrapRootWidget(UWidgetBlueprint* Blueprint, TSubclassOf<UPanelWidget> WrapperClass, FName WrapperName);

	/** Removes a widget and its descendants through the editor, including their Blueprint variable registrations. */
	UFUNCTION(BlueprintCallable, Category = "Widget Authoring")
	static bool RemoveNamedWidget(UWidgetBlueprint* Blueprint, UWidget* Widget);

	/**
	 * Creates an editable, three-key opacity pulse for a named widget: full opacity, LowestOpacity at the middle,
	 * full opacity again after DurationSeconds. When the Blueprint already has an animation of that name bound to
	 * that widget, its keys and length are replaced instead. Returns false and logs the reason on failure.
	 */
	UFUNCTION(BlueprintCallable, Category = "Widget Authoring")
	static bool CreateOpacityPulse(
		UWidgetBlueprint* Blueprint, FName AnimationName, FName WidgetName, float DurationSeconds, float LowestOpacity);
};
