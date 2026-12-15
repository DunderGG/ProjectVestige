// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeWidgetAuthoringLibrary.h"

#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Widget.h"
#include "MovieScene.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Tracks/MovieSceneFloatTrack.h"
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

bool UVestigeWidgetAuthoringLibrary::CreateOpacityPulse(UWidgetBlueprint* Blueprint, FName AnimationName, FName WidgetName)
{
	if (!Blueprint || !Blueprint->WidgetTree || AnimationName.IsNone() || WidgetName.IsNone()
		|| StaticFindObjectFast(UObject::StaticClass(), Blueprint, AnimationName))
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot create opacity pulse %s: invalid blueprint or animation name."),
			*AnimationName.ToString());
		return false;
	}
	UWidget* Target = Blueprint->WidgetTree->FindWidget(WidgetName);
	if (!Target)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot create opacity pulse %s: widget %s is missing."), *AnimationName.ToString(),
			*WidgetName.ToString());
		return false;
	}

	Blueprint->Modify();
	UWidgetAnimation* Animation = NewObject<UWidgetAnimation>(Blueprint, AnimationName, RF_Transactional);
	Animation->SetDisplayLabel(AnimationName.ToString());
	Animation->MovieScene = NewObject<UMovieScene>(Animation, AnimationName, RF_Transactional);
	UMovieScene* Scene = Animation->MovieScene;
	Scene->SetDisplayRate(FFrameRate(30, 1));
	const FFrameRate TickRate = Scene->GetTickResolution();
	const FFrameNumber End = (1.2 * TickRate).FloorToFrame();
	Scene->SetPlaybackRange(FFrameNumber(0), End.Value + 1);
	Scene->GetEditorData().WorkStart = 0.0;
	Scene->GetEditorData().WorkEnd = 1.2;
	const FGuid BindingId = Scene->AddPossessable(WidgetName.ToString(), Target->GetClass());
	FWidgetAnimationBinding Binding;
	Binding.WidgetName = WidgetName;
	Binding.AnimationGuid = BindingId;
	Animation->AnimationBindings.Add(Binding);
	UMovieSceneFloatTrack* Track = Scene->AddTrack<UMovieSceneFloatTrack>(BindingId);
	if (!Track)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot create opacity track for %s."), *AnimationName.ToString());
		return false;
	}
	Track->SetPropertyNameAndPath(TEXT("RenderOpacity"), TEXT("RenderOpacity"));
	UMovieSceneFloatSection* Section = Cast<UMovieSceneFloatSection>(Track->CreateNewSection());
	if (!Section)
	{
		return false;
	}
	Section->SetRange(Scene->GetPlaybackRange());
	Track->AddSection(*Section);
	Section->GetChannel().AddCubicKey(FFrameNumber(0), 1.f);
	Section->GetChannel().AddCubicKey((0.6 * TickRate).FloorToFrame(), 0.55f);
	Section->GetChannel().AddCubicKey(End, 1.f);
	Blueprint->Animations.Add(Animation);
	Blueprint->OnVariableAdded(AnimationName);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
}
