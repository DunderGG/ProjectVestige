// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeWidgetAuthoringLibrary.h"

#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/PanelWidget.h"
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

UPanelWidget* UVestigeWidgetAuthoringLibrary::WrapRootWidget(
	UWidgetBlueprint* Blueprint, TSubclassOf<UPanelWidget> WrapperClass, FName WrapperName)
{
	UClass* WrapperUClass = WrapperClass.Get();
	if (!Blueprint || !Blueprint->WidgetTree || !WrapperUClass || WrapperName.IsNone()
		|| !WrapperUClass->IsChildOf(UPanelWidget::StaticClass())
		|| WrapperUClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot wrap widget-tree root: invalid blueprint, class or name."));
		return nullptr;
	}

	UWidget* RootWidget = Blueprint->WidgetTree->RootWidget;
	if (!RootWidget)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot wrap widget-tree root: the tree has no root widget."));
		return nullptr;
	}

	if (UPanelWidget* ExistingWrapper = Cast<UPanelWidget>(RootWidget);
		ExistingWrapper && ExistingWrapper->GetFName() == WrapperName && ExistingWrapper->IsA(WrapperUClass))
	{
		return ExistingWrapper;
	}
	if (StaticFindObjectFast(UObject::StaticClass(), Blueprint->WidgetTree, WrapperName))
	{
		UE_LOG(
			LogVestigeEditor, Error, TEXT("Cannot wrap widget-tree root: %s is already used in the widget tree."), *WrapperName.ToString());
		return nullptr;
	}

	UPanelWidget* NameProbe = NewObject<UPanelWidget>(GetTransientPackage(), WrapperUClass, NAME_None, RF_Transient);
	FText NameError;
	if (!NameProbe || !FWidgetBlueprintOperationUtils::VerifyWidgetRename(Blueprint, NameProbe, FText::FromName(WrapperName), NameError))
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot use root wrapper name %s: %s"), *WrapperName.ToString(), *NameError.ToString());
		return nullptr;
	}

	const TArray<UWidget*> CreatedWrappers = FWidgetBlueprintOperationUtils::WrapWidgets(Blueprint, {RootWidget}, WrapperUClass);
	UPanelWidget* NewRoot = Cast<UPanelWidget>(Blueprint->WidgetTree->RootWidget);
	auto RestoreOriginalRoot = [Blueprint, RootWidget](FString& ErrorMessage) -> bool
	{
		UWidgetTree* WidgetTree = Blueprint ? Blueprint->WidgetTree : nullptr;
		if (!WidgetTree)
		{
			ErrorMessage = TEXT("The widget tree is unavailable.");
			return false;
		}
		if (WidgetTree->RootWidget == RootWidget)
		{
			return true;
		}
		FText RollbackError;
		if (!FWidgetBlueprintOperationUtils::ReplaceWidgetWithChild(Blueprint, WidgetTree->RootWidget, RollbackError))
		{
			ErrorMessage = RollbackError.ToString();
			if (ErrorMessage.IsEmpty())
			{
				ErrorMessage = TEXT("ReplaceWidgetWithChild rejected the generated root.");
			}
			return false;
		}
		if (WidgetTree->RootWidget != RootWidget)
		{
			ErrorMessage = TEXT("ReplaceWidgetWithChild did not restore the original root identity.");
			return false;
		}
		return true;
	};
	auto FailAfterWrap = [&RestoreOriginalRoot, &WrapperName](const TCHAR* Reason) -> UPanelWidget*
	{
		FString RollbackError;
		if (RestoreOriginalRoot(RollbackError))
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("Cannot wrap widget-tree root %s: %s. The original root was restored."),
				*WrapperName.ToString(), Reason);
		}
		else
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("Cannot wrap widget-tree root %s: %s. Rollback failed: %s"), *WrapperName.ToString(),
				Reason, *RollbackError);
		}
		return nullptr;
	};

	if (CreatedWrappers.Num() != 1 || !NewRoot || CreatedWrappers[0] != NewRoot || !NewRoot->IsA(WrapperUClass)
		|| NewRoot->GetChildrenCount() != 1 || NewRoot->GetChildAt(0) != RootWidget)
	{
		return FailAfterWrap(TEXT("the editor operation did not preserve the original root as its only child"));
	}

	FWidgetBlueprintOperationUtils::ToggleWidgetAsVariable(Blueprint, NewRoot, true, false);

	if (!FWidgetBlueprintOperationUtils::RenameWidget(Blueprint, NewRoot, WrapperName.ToString()))
	{
		return FailAfterWrap(TEXT("the editor operation could not assign the requested name"));
	}
	if (Blueprint->WidgetTree->RootWidget != NewRoot || NewRoot->GetFName() != WrapperName)
	{
		return FailAfterWrap(TEXT("the editor operation did not preserve the exact requested root name"));
	}

	return NewRoot;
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

namespace
{
	constexpr float MaxPulseSeconds = 60.f;

	/** Writes the three keys and the playback range of a pulse of the given length into a float opacity section. */
	void WriteOpacityPulseKeys(UMovieScene& Scene, UMovieSceneFloatSection& Section, float DurationSeconds, float LowestOpacity)
	{
		const FFrameRate TickRate = Scene.GetTickResolution();
		const FFrameNumber End = (DurationSeconds * TickRate).FloorToFrame();
		Scene.SetPlaybackRange(FFrameNumber(0), End.Value + 1);
		Scene.GetEditorData().WorkStart = 0.0;
		Scene.GetEditorData().WorkEnd = DurationSeconds;
		Section.SetRange(Scene.GetPlaybackRange());
		FMovieSceneFloatChannel& Channel = Section.GetChannel();
		Channel.Reset();
		Channel.AddCubicKey(FFrameNumber(0), 1.f);
		Channel.AddCubicKey((0.5 * DurationSeconds * TickRate).FloorToFrame(), LowestOpacity);
		Channel.AddCubicKey(End, 1.f);
	}

	/** Returns the opacity section of the animation if it is bound to the named widget, otherwise null. */
	UMovieSceneFloatSection* FindOpacitySection(UWidgetAnimation& Animation, FName WidgetName)
	{
		UMovieScene* Scene = Animation.MovieScene;
		if (!Scene)
		{
			return nullptr;
		}
		for (const FWidgetAnimationBinding& Binding : Animation.AnimationBindings)
		{
			if (Binding.WidgetName != WidgetName)
			{
				continue;
			}
			// FindTrack asserts on an invalid GUID, which a damaged or hand-edited animation can hold.
			if (!Binding.AnimationGuid.IsValid())
			{
				continue;
			}
			const UMovieSceneFloatTrack* Track = Scene->FindTrack<UMovieSceneFloatTrack>(Binding.AnimationGuid, TEXT("RenderOpacity"));
			if (Track && Track->GetAllSections().Num() == 1)
			{
				return Cast<UMovieSceneFloatSection>(Track->GetAllSections()[0]);
			}
		}
		return nullptr;
	}

	/** Moves an animation that failed halfway out of the Blueprint, so its name is free and a retry doesn't find it. */
	void DiscardUnfinishedAnimation(UWidgetAnimation& Animation)
	{
		Animation.Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
		Animation.MarkAsGarbage();
	}
}

bool UVestigeWidgetAuthoringLibrary::CreateOpacityPulse(
	UWidgetBlueprint* Blueprint, FName AnimationName, FName WidgetName, float DurationSeconds, float LowestOpacity)
{
	if (!Blueprint || !Blueprint->WidgetTree || AnimationName.IsNone() || WidgetName.IsNone() || !(DurationSeconds > 0.f)
		|| DurationSeconds > MaxPulseSeconds || !(LowestOpacity >= 0.f && LowestOpacity < 1.f))
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot create opacity pulse %s: invalid blueprint, name, duration or lowest opacity."),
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

	if (UObject* Existing = StaticFindObjectFast(UObject::StaticClass(), Blueprint, AnimationName))
	{
		UWidgetAnimation* ExistingAnimation = Cast<UWidgetAnimation>(Existing);
		UMovieSceneFloatSection* ExistingSection = ExistingAnimation ? FindOpacitySection(*ExistingAnimation, WidgetName) : nullptr;
		if (!ExistingSection)
		{
			UE_LOG(LogVestigeEditor, Error,
				TEXT("Cannot create opacity pulse %s: the name is used by something that is not an opacity pulse of %s."),
				*AnimationName.ToString(), *WidgetName.ToString());
			return false;
		}
		ExistingAnimation->Modify();
		ExistingAnimation->MovieScene->Modify();
		ExistingSection->Modify();
		WriteOpacityPulseKeys(*ExistingAnimation->MovieScene, *ExistingSection, DurationSeconds, LowestOpacity);
		FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
		return true;
	}

	Blueprint->Modify();
	UWidgetAnimation* Animation = NewObject<UWidgetAnimation>(Blueprint, AnimationName, RF_Transactional);
	Animation->SetDisplayLabel(AnimationName.ToString());
	Animation->MovieScene = NewObject<UMovieScene>(Animation, AnimationName, RF_Transactional);
	UMovieScene* Scene = Animation->MovieScene;
	Scene->SetDisplayRate(FFrameRate(30, 1));
	const FGuid BindingId = Scene->AddPossessable(WidgetName.ToString(), Target->GetClass());
	FWidgetAnimationBinding Binding;
	Binding.WidgetName = WidgetName;
	Binding.AnimationGuid = BindingId;
	Animation->AnimationBindings.Add(Binding);
	UMovieSceneFloatTrack* Track = Scene->AddTrack<UMovieSceneFloatTrack>(BindingId);
	if (!Track)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot create opacity track for %s."), *AnimationName.ToString());
		DiscardUnfinishedAnimation(*Animation);
		return false;
	}
	Track->SetPropertyNameAndPath(TEXT("RenderOpacity"), TEXT("RenderOpacity"));
	UMovieSceneFloatSection* Section = Cast<UMovieSceneFloatSection>(Track->CreateNewSection());
	if (!Section)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("Cannot create opacity section for %s."), *AnimationName.ToString());
		DiscardUnfinishedAnimation(*Animation);
		return false;
	}
	Track->AddSection(*Section);
	WriteOpacityPulseKeys(*Scene, *Section, DurationSeconds, LowestOpacity);
	Blueprint->Animations.Add(Animation);
	Blueprint->OnVariableAdded(AnimationName);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	return true;
}
