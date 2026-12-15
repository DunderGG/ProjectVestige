// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeWidgetAuthoringLibrary.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Widget.h"
#include "VestigeEditorLog.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintOperationUtils.h"

UWidget* UVestigeWidgetAuthoringLibrary::AddNamedWidget(
	UWidgetBlueprint* Blueprint, TSubclassOf<UWidget> WidgetClass, FName WidgetName, UWidget* Parent)
{
	if (!Blueprint || !Blueprint->WidgetTree || !WidgetClass || WidgetName.IsNone()
		|| WidgetClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot add widget %s: invalid blueprint, class or name."), *WidgetName.ToString());
		return nullptr;
	}
	UWidgetTree* Tree = Blueprint->WidgetTree;
	if ((Parent && (Parent->GetOuter() != Tree || Tree->FindWidget(Parent->GetFName()) != Parent))
		|| StaticFindObjectFast(UObject::StaticClass(), Tree, WidgetName))
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot add widget %s: parent is outside the tree or name already exists."),
			*WidgetName.ToString());
		return nullptr;
	}
	FText Error;
	if (!FWidgetBlueprintOperationUtils::CanAddToParent(Blueprint, Parent, Error))
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot add widget %s: %s"), *WidgetName.ToString(), *Error.ToString());
		return nullptr;
	}
	UWidget* Widget = Tree->ConstructWidget<UWidget>(WidgetClass, WidgetName);
	if (!Widget)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot construct widget %s."), *WidgetName.ToString());
		return nullptr;
	}
	if (!FWidgetBlueprintOperationUtils::AddWidget(Blueprint, Widget, Parent, INDEX_NONE, Error))
	{
		if (Widget->GetOuter() == Tree)
		{
			FWidgetBlueprintOperationUtils::RemoveTransientWidgetFromTree(Blueprint, Widget);
		}
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot register widget %s: %s"), *WidgetName.ToString(), *Error.ToString());
		return nullptr;
	}
	return Widget;
}

bool UVestigeWidgetAuthoringLibrary::RemoveNamedWidget(UWidgetBlueprint* Blueprint, UWidget* Widget)
{
	if (!Blueprint || !Blueprint->WidgetTree || !Widget || Widget->GetOuter() != Blueprint->WidgetTree
		|| Blueprint->WidgetTree->FindWidget(Widget->GetFName()) != Widget)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot remove a widget outside the blueprint's tree."));
		return false;
	}
	FText Error;
	if (!FWidgetBlueprintOperationUtils::RemoveWidget(Blueprint, Widget, Error))
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot remove widget %s: %s"), *Widget->GetName(), *Error.ToString());
		return false;
	}
	return true;
}
