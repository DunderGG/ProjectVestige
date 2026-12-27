// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeHUD.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "AbilitySystem/VestigeStaminaSet.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Audio/VestigeVoiceComponent.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "CommonActivatableWidget.h"
#include "CommonInputSubsystem.h"
#include "CommonInputTypeEnum.h"
#include "Content/VestigeCalendar.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeZoneData.h"
#include "Characters/VestigeConversationComponent.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Core/VestigeLog.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmShippingSubsystem.h"
#include "Farming/FarmTargetingComponent.h"
#include "Farming/FarmTileState.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/NavigationConfig.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagContainer.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/VestigePlayerCharacter.h"
#include "Player/VestigePauseStateSource.h"
#include "Save/VestigeSaveSubsystem.h"
#include "Time/VestigeClockSubsystem.h"
#include "TimerManager.h"
#include "UI/VestigeBagWidget.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeDialogueWidget.h"
#include "UI/VestigeFeedbackResponses.h"
#include "UI/VestigeFocusMarkerComponent.h"
#include "UI/VestigeHudSettings.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeMenuWidget.h"
#include "UI/VestigeNavigationConfig.h"
#include "UI/VestigePauseMenuWidget.h"
#include "UI/VestigeSettingsWidget.h"
#include "UI/VestigeTargetCardPresenter.h"
#include "UI/VestigeTargetCardView.h"

#define LOCTEXT_NAMESPACE "VestigeHUD"

namespace VestigeHudClock
{
	constexpr int32 HoursPerDay = 24;

	/** The clock moves in steps of this many minutes, so it doesn't flicker every game minute. */
	constexpr int32 StepMinutes = 10;

	/**
	 * Hours since midnight, rounded down to the clock's step, in minutes. Counted as the clock counts its minutes, so the shown
	 * time agrees with the clock's events.
	 */
	int32 ToShownMinutes(float Hours)
	{
		return VestigeClock::ToWholeMinutes(Hours) / StepMinutes * StepMinutes;
	}

	/** A 24-hour clock, like "18:40". Minutes past midnight of the next day wrap around to 00:00. */
	FText Format(int32 Minutes)
	{
		FNumberFormattingOptions TwoDigits;
		TwoDigits.SetMinimumIntegralDigits(2).SetUseGrouping(false);
		return FText::FormatNamed(LOCTEXT("Clock", "{Hours}:{Minutes}"), TEXT("Hours"),
			FText::AsNumber((Minutes / VestigeClock::MinutesPerHour) % HoursPerDay, &TwoDigits), TEXT("Minutes"),
			FText::AsNumber(Minutes % VestigeClock::MinutesPerHour, &TwoDigits));
	}
}

AVestigeHUD::AVestigeHUD()
{
	// The camera is updated by the world before PostUpdateWork. The compass needs the final view for this frame.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	Voice = CreateDefaultSubobject<UVestigeVoiceComponent>(TEXT("Voice"));
	FocusMarker = CreateDefaultSubobject<UVestigeFocusMarkerComponent>(TEXT("FocusMarker"));
}

void AVestigeHUD::BeginPlay()
{
	Super::BeginPlay();

	MaxMessages = UVestigeHudSettings::Get().GetMaxMessages();

	// A widget needs a local player on screen: CreateWidget refuses a controller without one.
	const UWorld* World = GetWorld();
	if (!PlayerOwner || !PlayerOwner->GetLocalPlayer() || !World || !World->GetGameViewport())
	{
		SetActorTickEnabled(false);
		return;
	}
	if (!LayoutWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Layout Widget Class is set, so the HUD shows nothing. Set it on BP_HUD.");
		SetActorTickEnabled(false);
		return;
	}
	if (!HudWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No HUD Widget Class is set, so the HUD shows nothing. Set it on BP_HUD.");
		SetActorTickEnabled(false);
		return;
	}
	const FString MapPackage = World->GetOutermost()->GetName();
	const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(World);
	ZoneData = Catalog ? UVestigeZoneData::FindForMap(*Catalog, MapPackage) : nullptr;
	if (!ZoneData)
	{
		VESTIGE_LOG(this, LogVestige, Log, "No zone names the map {Map}, so the HUD shows no compass, vignette or idle texts.", MapPackage);
	}
	if (!DialogueWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Dialogue Widget Class is set, so talks show no box. Set it on BP_HUD.");
	}
	if (!BagWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Bag Widget Class is set, so the bag key does nothing. Set it on BP_HUD.");
	}
	if (!PauseMenuWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Pause Menu Widget Class is set, so the menu key does nothing. Set it on BP_HUD.");
	}
	if (!SettingsWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Settings Widget Class is set, so the settings can't open. Set it on BP_HUD.");
	}

	// The layout is the one widget added to the screen; the HUD and the screens are pushed onto its layers.
	Layout = CreateWidget<UVestigeLayoutWidget>(PlayerOwner, LayoutWidgetClass);
	if (!Layout)
	{
		SetActorTickEnabled(false);
		return;
	}
	Layout->AddToPlayerScreen();
	// A focused button takes Tab as "focus next" before the screens' actions see it (Systems/06-UserInterface.md).
	if (FSlateApplication::IsInitialized())
	{
		if (const TSharedPtr<FSlateUser> SlateUser = PlayerOwner->GetLocalPlayer()->GetSlateUser())
		{
			NavigationConfig = VestigeUI::MakeNavigationConfig();
			NavigationUser = SlateUser;
			SlateUser->SetUserNavigationConfig(NavigationConfig);
		}
	}
#if WITH_EDITOR
	// As Lyra's UGameUIPolicy does in the editor: so a gamepad works in Play in Editor without a click in the viewport first.
	if (GIsEditor)
	{
		constexpr int32 PrimaryUserIndex = 0;
		FSlateApplication::Get().SetUserFocusToGameViewport(PrimaryUserIndex);
	}
#endif
	HudWidget = Layout->PushToLayer(EVestigeUILayer::Game, HudWidgetClass);
	if (!HudWidget)
	{
		SetActorTickEnabled(false);
		return;
	}

	// First, so the first hints and prompt already name the keys of the device in use.
	FollowInputMethod();

	// Each follow refreshes its texts at once, which now reach the widget.
	Clock = UVestigeClockSubsystem::Get(World);
	HudWidget->SetCompassZone(ZoneData);
	HudWidget->SetStatusZone(ZoneData);
	// Before the idle rotation starts, so the first note waits for FollowPawn, which knows whether something is targeted.
	if (IVestigePauseStateSource* PauseSource = Cast<IVestigePauseStateSource>(PlayerOwner))
	{
		SetScreenHold(EVestigeIdleHold::Pause, PlayerOwner->IsPaused());
		PauseSource->GetPauseStateChanged().AddUObject(this, &AVestigeHUD::HandlePauseChanged);
	}
	if (ZoneData)
	{
		StartIdleRotation(ZoneData->GetTips(), ZoneData->GetLoreNotes());
	}
	else
	{
		StartIdleRotation({}, {});
	}
	SetActorTickEnabled(Clock.IsValid() || ZoneData != nullptr);
	if (ZoneData)
	{
		RefreshCompass();
	}
	PlayerOwner->OnPossessedPawnChanged.AddDynamic(this, &AVestigeHUD::FollowPawn);
	FollowPawn(nullptr, PlayerOwner->GetPawn());
	FollowShipment();
	FollowConversation();
	FollowAbilitySystem();
	FocusMarker->Start(HudWidget->GetFocusPrompt(), HudWidget, AbilitySystem.Get());
	if (!FeedbackResponses)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Feedback Responses are set, so the HUD shows no messages. Set them on BP_HUD.");
	}
	else if (UVestigeFeedbackSubsystem* Feedback = World->GetSubsystem<UVestigeFeedbackSubsystem>())
	{
		Feedback->OnFeedback.AddUObject(this, &AVestigeHUD::ShowFeedback);
	}
	MessagesChanged();
}

void AVestigeHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(LeaveTimer);
	IdleRotation.Stop();
	if (IVestigePauseStateSource* PauseSource = Cast<IVestigePauseStateSource>(PlayerOwner))
	{
		PauseSource->GetPauseStateChanged().RemoveAll(this);
	}
	if (PlayerOwner)
	{
		PlayerOwner->OnPossessedPawnChanged.RemoveDynamic(this, &AVestigeHUD::FollowPawn);
	}
	StopFollowingPawn();
	// Before the layout goes below, which closes an open screen.
	UCommonActivatableWidget* const Screens[] = {Bag.Get(), SettingsScreen.Get(), PauseMenu.Get()};
	for (UCommonActivatableWidget* Screen : Screens)
	{
		if (Screen)
		{
			Screen->OnActivated().RemoveAll(this);
			Screen->OnDeactivated().RemoveAll(this);
		}
	}
	Bag.Reset();
	SettingsScreen.Reset();
	PauseMenu.Reset();
	if (UVestigeConversationComponent* CurrentConversation = Conversation.Get())
	{
		CurrentConversation->OnConversationStarted.RemoveAll(this);
		CurrentConversation->OnConversationEnded.RemoveAll(this);
	}
	if (UAbilitySystemComponent* CurrentAbilitySystem = AbilitySystem.Get())
	{
		CurrentAbilitySystem->GetGameplayAttributeValueChangeDelegate(UVestigeStaminaSet::GetStaminaAttribute()).RemoveAll(this);
		CurrentAbilitySystem->GetGameplayAttributeValueChangeDelegate(UVestigeStaminaSet::GetMaxStaminaAttribute()).RemoveAll(this);
		CurrentAbilitySystem->RegisterGameplayTagEvent(VestigeGameplayTags::State_OutOfStamina).RemoveAll(this);
		CurrentAbilitySystem->RegisterGameplayTagEvent(VestigeGameplayTags::State_Exhausted).RemoveAll(this);
	}
	if (UVestigeFeedbackSubsystem* Feedback = UWorld::GetSubsystem<UVestigeFeedbackSubsystem>(GetWorld()))
	{
		Feedback->OnFeedback.RemoveAll(this);
	}
	// The shipment is the game instance's, which outlives this map.
	if (UFarmShippingSubsystem* Shipping = UFarmShippingSubsystem::Get(GetWorld()))
	{
		Shipping->OnShipmentChanged.RemoveAll(this);
	}
	if (UCommonInputSubsystem* CurrentInputMethod = InputMethod.Get())
	{
		CurrentInputMethod->OnInputMethodChangedNative.RemoveAll(this);
	}

	if (const TSharedPtr<FSlateUser> SlateUser = NavigationUser.Pin())
	{
		if (SlateUser->GetUserNavigationConfig() == NavigationConfig)
		{
			SlateUser->SetUserNavigationConfig(nullptr);
		}
	}
	NavigationUser.Reset();
	NavigationConfig.Reset();

	// The widgets' outer is the game instance, which outlives this map, so they are let go here. The layout takes the HUD and the
	// screens on its stacks with it.
	if (Layout)
	{
		Layout->RemoveFromParent();
		Layout = nullptr;
	}
	else if (HudWidget)
	{
		HudWidget->RemoveFromParent();
	}
	HudWidget = nullptr;
	ZoneData = nullptr;
	Super::EndPlay(EndPlayReason);
}

void AVestigeHUD::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Keep sampling a configured compass even while an input is missing, so it can recover.
	if (ZoneData)
	{
		RefreshCompass();
	}
	const UVestigeClockSubsystem* CurrentClock = Clock.Get();
	if (!CurrentClock)
	{
		return;
	}
	if (CurrentClock->GetCurrentDay() != StatusDay || VestigeHudClock::ToShownMinutes(CurrentClock->GetTimeOfDay()) != StatusClockMinutes)
	{
		RefreshStatusText();
	}
}

void AVestigeHUD::RefreshCompass()
{
	if (!HudWidget)
	{
		return;
	}
	const APawn* ViewedPawn = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
	const APlayerCameraManager* Camera = PlayerOwner ? PlayerOwner->PlayerCameraManager : nullptr;
	FVector2D ScreenPosition;
	int32 ViewportWidth = 0;
	int32 ViewportHeight = 0;
	if (ZoneData && ViewedPawn && Camera)
	{
		PlayerOwner->GetViewportSize(ViewportWidth, ViewportHeight);
	}
	const float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
	if (!ZoneData || !ViewedPawn || !Camera || ViewportWidth <= 0 || ViewportHeight <= 0 || ViewportScale <= 0.f
		|| !PlayerOwner->ProjectWorldLocationToScreen(ViewedPawn->GetActorLocation(), ScreenPosition, true))
	{
		HudWidget->SetCompassAvailable(false);
		return;
	}
	HudWidget->SetCompassView(
		UVestigeCompassWidget::GetViewYaw(Camera->GetCameraRotation()), ScreenPosition.X / ViewportScale, ViewportWidth / ViewportScale);
	HudWidget->SetCompassAvailable(true);
}

#if WITH_DEV_AUTOMATION_TESTS
void AVestigeHUD::FollowClockForTests()
{
	Clock = UVestigeClockSubsystem::Get(GetWorld());
}
#endif

void AVestigeHUD::RefreshStatusText()
{
	const UVestigeClockSubsystem* CurrentClock = Clock.Get();
	if (!HudWidget || !CurrentClock)
	{
		return;
	}

	if (CurrentClock->GetCurrentDay() != StatusDay)
	{
		const FVestigeDate Today = CurrentClock->GetDate();
		StatusDay = Today.Day;
		HudWidget->SetDateText(FormatDate(Today, CurrentClock->GetCalendar().GetSeasonName(Today)));
	}
	const int32 ShownMinutes = VestigeHudClock::ToShownMinutes(CurrentClock->GetTimeOfDay());
	if (ShownMinutes != StatusClockMinutes)
	{
		StatusClockMinutes = ShownMinutes;
		HudWidget->SetClockText(VestigeHudClock::Format(StatusClockMinutes));
	}
}

FText AVestigeHUD::FormatDate(const FVestigeDate& Date, const FText& SeasonName)
{
	if (SeasonName.IsEmpty())
	{
		return FText::FormatNamed(LOCTEXT("DateWithoutSeason", "Day {Day}"), TEXT("Day"), Date.Day);
	}
	return FText::FormatNamed(
		LOCTEXT("Date", "{Season}, Day {DayOfSeason}"), TEXT("Season"), SeasonName, TEXT("DayOfSeason"), Date.DayOfSeason);
}

void AVestigeHUD::FollowInputMethod()
{
	// Common Input sorts every key, button, mouse move and touch by the key itself, and is what Common UI's menus will
	// follow too (Systems.md, section 5, gamepad key hints).
	InputMethod = UCommonInputSubsystem::Get(PlayerOwner ? PlayerOwner->GetLocalPlayer() : nullptr);
	if (UCommonInputSubsystem* CurrentInputMethod = InputMethod.Get())
	{
		HintDevice = VestigeKeyHints::GetHintDevice(CurrentInputMethod->GetCurrentInputType());
		CurrentInputMethod->OnInputMethodChangedNative.AddUObject(this, &AVestigeHUD::UpdateHintDevice);
	}
}

void AVestigeHUD::UpdateHintDevice(ECommonInputType InputType)
{
	const EVestigeHintDevice NewDevice = VestigeKeyHints::GetHintDevice(InputType);
	if (NewDevice == HintDevice)
	{
		return;
	}
	HintDevice = NewDevice;
	RefreshPromptText();
}

void AVestigeHUD::FollowPawn(APawn* OldPawn, APawn* NewPawn)
{
	StopFollowingPawn();
	if (HudWidget)
	{
		if (NewPawn)
		{
			RefreshStamina();
		}
		else
		{
			HudWidget->SetStamina(FText::GetEmpty(), 0, 0, false, false);
		}
	}
	Farmer = Cast<AVestigePlayerCharacter>(NewPawn);
	if (AVestigePlayerCharacter* NewFarmer = Farmer.Get())
	{
		NewFarmer->OnBagRequested.AddUObject(this, &AVestigeHUD::ShowBag);
	}

	Interaction = NewPawn ? NewPawn->FindComponentByClass<UVestigeInteractionComponent>() : nullptr;
	if (UVestigeInteractionComponent* NewInteraction = Interaction.Get())
	{
		NewInteraction->OnFocusChanged.AddUObject(this, &AVestigeHUD::RefreshPromptText);
	}
	RefreshPromptText();
	FocusMarker->Follow(NewPawn);

	Targeting = NewPawn ? NewPawn->FindComponentByClass<UFarmTargetingComponent>() : nullptr;
	if (UFarmTargetingComponent* NewTargeting = Targeting.Get())
	{
		NewTargeting->OnTargetTileChanged.AddUObject(this, &AVestigeHUD::FollowTargetFieldOf);
	}
	FollowTargetField();
}

void AVestigeHUD::StopFollowingPawn()
{
	FocusMarker->Follow(nullptr);
	if (AVestigePlayerCharacter* OldFarmer = Farmer.Get())
	{
		OldFarmer->OnBagRequested.RemoveAll(this);
	}
	if (UVestigeInteractionComponent* OldInteraction = Interaction.Get())
	{
		OldInteraction->OnFocusChanged.RemoveAll(this);
	}
	if (UFarmTargetingComponent* OldTargeting = Targeting.Get())
	{
		OldTargeting->OnTargetTileChanged.RemoveAll(this);
	}
	Targeting.Reset();
	StopFollowingTargetField();
}

void AVestigeHUD::FollowTargetField()
{
	// The target's grid can change its field (a field found later, a new game), so this runs on every target change.
	UFarmTargetingComponent* CurrentTargeting = Targeting.Get();
	AFarmGrid* Grid = CurrentTargeting ? CurrentTargeting->GetGrid() : nullptr;
	if (Grid && !Grid->IsFieldReady())
	{
		WaitForField(*Grid);
	}
	UFarmField* NewField = Grid && Grid->IsFieldReady() ? Grid->GetField() : nullptr;
	if (NewField != TileField.Get())
	{
		StopFollowingTileField();
		TileField = NewField;
		if (NewField)
		{
			NewField->OnTileChanged.AddUObject(this, &AVestigeHUD::RefreshTargetCardIfTarget);
			NewField->OnTilesChanged.AddUObject(this, &AVestigeHUD::RefreshTargetCard);
		}
	}
	RefreshTargetCard();
}

void AVestigeHUD::WaitForField(AFarmGrid& Grid)
{
	if (FieldReadyGrid.Get() == &Grid)
	{
		return;
	}
	if (AFarmGrid* OldGrid = FieldReadyGrid.Get())
	{
		OldGrid->OnFieldReady.RemoveAll(this);
	}
	FieldReadyGrid = &Grid;
	Grid.OnFieldReady.AddUObject(this, &AVestigeHUD::FollowReadyField);
}

void AVestigeHUD::FollowReadyField()
{
	// The grid's event fires only once, so the HUD stops waiting for it.
	if (AFarmGrid* Grid = FieldReadyGrid.Get())
	{
		Grid->OnFieldReady.RemoveAll(this);
	}
	FieldReadyGrid.Reset();
	FollowTargetField();
}

void AVestigeHUD::StopFollowingTileField()
{
	if (UFarmField* OldField = TileField.Get())
	{
		OldField->OnTileChanged.RemoveAll(this);
		OldField->OnTilesChanged.RemoveAll(this);
	}
	TileField.Reset();
}

void AVestigeHUD::StopFollowingTargetField()
{
	StopFollowingTileField();
	if (AFarmGrid* Grid = FieldReadyGrid.Get())
	{
		Grid->OnFieldReady.RemoveAll(this);
	}
	FieldReadyGrid.Reset();
}

void AVestigeHUD::FollowTargetFieldOf(const TOptional<FIntPoint>& Tile)
{
	FollowTargetField();
}

void AVestigeHUD::RefreshTargetCardIfTarget(const FIntPoint& Coordinates)
{
	const UFarmTargetingComponent* CurrentTargeting = Targeting.Get();
	const TOptional<FIntPoint> Target = CurrentTargeting ? CurrentTargeting->GetTargetTile() : TOptional<FIntPoint>();
	if (Target.IsSet() && Target.GetValue() == Coordinates)
	{
		RefreshTargetCard();
	}
}

void AVestigeHUD::RefreshTargetCard()
{
	if (!HudWidget)
	{
		return;
	}

	const UFarmTargetingComponent* CurrentTargeting = Targeting.Get();
	const UFarmField* CurrentField = TileField.Get();
	const TOptional<FIntPoint>& Target = CurrentTargeting ? CurrentTargeting->GetTargetTile() : TOptional<FIntPoint>();
	const FFarmTileState* Tile = CurrentField && Target.IsSet() ? CurrentField->GetTile(Target.GetValue()) : nullptr;
	const UVestigeInteractionComponent* CurrentInteraction = Interaction.Get();
	AActor* Focus = CurrentInteraction ? CurrentInteraction->GetFocusedActor() : nullptr;
	const bool bFocusedGrid = Focus && Focus == (CurrentTargeting ? CurrentTargeting->GetGrid() : nullptr);
	FVestigeTargetCardTarget CardTarget;
	CardTarget.Focus = Focus;
	CardTarget.Interactor = CurrentInteraction ? CurrentInteraction->GetOwner() : nullptr;
	CardTarget.Option = CurrentInteraction ? &CurrentInteraction->GetFocusedOption() : nullptr;
	CardTarget.Tile = Tile;
	CardTarget.bFocusIsGrid = bFocusedGrid;
	CardTarget.Catalog = UVestigeContentCatalog::Get(GetWorld());
	if (const TOptional<FVestigeTargetCardView> View = TargetCardPresenter.Present(CardTarget))
	{
		HudWidget->SetTargetCard(View.GetValue());
	}
	IdleRotation.SetTargetShown(Focus != nullptr || Tile != nullptr);
}

void AVestigeHUD::FollowShipment()
{
	if (UFarmShippingSubsystem* Shipping = UFarmShippingSubsystem::Get(GetWorld()))
	{
		Shipping->OnShipmentChanged.AddUObject(this, &AVestigeHUD::RefreshTargetCard);
	}
}

void AVestigeHUD::StartIdleRotation(const TArray<FText>& Tips, const TArray<FText>& Lore)
{
	IdleRotation.Start(*this, Tips, Lore, UVestigeHudSettings::Get().GetIdleSeconds(),
		FOnVestigeIdleTextChanged::CreateUObject(HudWidget.Get(), &UVestigeHudWidget::SetIdleCardText));
}

void AVestigeHUD::SetScreenHold(EVestigeIdleHold Hold, bool bHeld)
{
	IdleRotation.SetHold(Hold, bHeld);
	FocusMarker->SetHold(Hold, bHeld);
}

void AVestigeHUD::HandlePauseChanged(bool bPaused)
{
	SetScreenHold(EVestigeIdleHold::Pause, bPaused);
}

void AVestigeHUD::RefreshPromptText()
{
	RefreshTargetCard();
	if (!HudWidget)
	{
		return;
	}

	const UVestigeInteractionComponent* CurrentInteraction = Interaction.Get();
	const AVestigePlayerCharacter* CurrentFarmer = Farmer.Get();
	if (!CurrentInteraction || !CurrentFarmer || !CurrentInteraction->GetFocusedActor())
	{
		HudWidget->SetPrompt(FVestigeKeyHint());
		return;
	}
	const FVestigeInteractionOption& Option = CurrentInteraction->GetFocusedOption();
	const FVestigeKeyHint StepHint =
		Option.StepText.IsEmpty() ? FVestigeKeyHint() : FVestigeKeyHint{CurrentFarmer->GetStepKeys(HintDevice), Option.StepText};
	// A key in front of a reason would read as an offer.
	const FText InteractKey = Option.bIsReason ? FText::GetEmpty() : CurrentFarmer->GetInteractKey(HintDevice);
	HudWidget->SetPrompt({InteractKey, Option.Text}, StepHint);
}

void AVestigeHUD::FollowConversation()
{
	const APlayerState* PlayerState = PlayerOwner ? PlayerOwner->PlayerState.Get() : nullptr;
	Conversation = PlayerState ? PlayerState->FindComponentByClass<UVestigeConversationComponent>() : nullptr;
	if (UVestigeConversationComponent* CurrentConversation = Conversation.Get())
	{
		CurrentConversation->OnConversationStarted.AddUObject(this, &AVestigeHUD::ShowDialogue);
		CurrentConversation->OnConversationEnded.AddUObject(this, &AVestigeHUD::HideDialogue);
		if (Voice)
		{
			Voice->Follow(*CurrentConversation);
		}
	}
}

void AVestigeHUD::ShowDialogue()
{
	SetScreenHold(EVestigeIdleHold::Talk, true);
	if (HudWidget)
	{
		HudWidget->SetTalking(true);
	}

	// The box finds the conversation component itself and closes when the talk ends. Without a box the talk would run unseen with
	// the clock held and nothing to end it, so it ends at once.
	const bool bBoxShown = Layout && DialogueWidgetClass && Layout->PushToLayer(EVestigeUILayer::Menu, DialogueWidgetClass);
	if (UVestigeConversationComponent* CurrentConversation = Conversation.Get(); !bBoxShown && CurrentConversation)
	{
		CurrentConversation->EndConversation();
	}
}

void AVestigeHUD::HideDialogue()
{
	SetScreenHold(EVestigeIdleHold::Talk, false);
	if (HudWidget)
	{
		HudWidget->SetTalking(false);
	}
}

template <typename T>
void AVestigeHUD::PushScreen(TSubclassOf<T> ScreenClass, TWeakObjectPtr<T>& Screen, EVestigeIdleHold Hold,
	void (UVestigeHudWidget::*SetOpen)(bool), TIdentity_T<TFunction<void(T&)>> Prepare)
{
	// Pressed while the screen it pushed is still open (a key that arrives in the frame it opens): nothing more to push.
	const T* OpenScreen = Screen.Get();
	if (!Layout || !ScreenClass || (OpenScreen && OpenScreen->IsActivated()))
	{
		return;
	}
	Screen = Layout->PushToLayer(EVestigeUILayer::Menu, ScreenClass,
		[this, Hold, SetOpen, &Prepare](T& Instance)
		{
			// The stack pools its widgets, so the same instance comes back: it is bound the first time only, before its first
			// activation.
			if (!Instance.OnActivated().IsBoundToObject(this))
			{
				Instance.OnActivated().AddUObject(this, &AVestigeHUD::SetScreenOpen, Hold, SetOpen, true);
				Instance.OnDeactivated().AddUObject(this, &AVestigeHUD::SetScreenOpen, Hold, SetOpen, false);
			}
			if (Prepare)
			{
				Prepare(Instance);
			}
		});
}

void AVestigeHUD::SetScreenOpen(EVestigeIdleHold Hold, void (UVestigeHudWidget::*SetOpen)(bool), bool bOpen)
{
	SetScreenHold(Hold, bOpen);
	if (HudWidget)
	{
		(HudWidget.Get()->*SetOpen)(bOpen);
	}
}

void AVestigeHUD::ShowBag()
{
	PushScreen(BagWidgetClass, Bag, EVestigeIdleHold::Bag, &UVestigeHudWidget::SetBagOpen);
}

void AVestigeHUD::ShowPauseMenu()
{
	PushScreen(PauseMenuWidgetClass, PauseMenu, EVestigeIdleHold::PauseMenu, &UVestigeHudWidget::SetPauseMenuOpen,
		[this](UVestigePauseMenuWidget& Screen)
		{
			Screen.OnSettingsRequested.BindUObject(this, &AVestigeHUD::ShowSettings);
			Screen.OnQuitToTitleRequested.BindUObject(this, &AVestigeHUD::RequestQuitToTitle);
			Screen.OnQuitToDesktopRequested.BindUObject(this, &AVestigeHUD::RequestQuitToDesktop);
			Screen.ShowChoices();
		});
}

void AVestigeHUD::RequestQuitToTitle()
{
	if (bLeaving)
	{
		return;
	}
	bLeaving = true;
	if (UVestigePauseMenuWidget* Menu = PauseMenu.Get())
	{
		Menu->SetIgnoringPresses(true);
	}
	constexpr bool bLoop = false;
	GetWorldTimerManager().SetTimer(LeaveTimer, this, &AVestigeHUD::SubmitQuitToTitle, VestigeUI::LeaveDelaySeconds, bLoop);
}

void AVestigeHUD::SubmitQuitToTitle()
{
	UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(GetWorld());
	if (!Saves)
	{
		VESTIGE_LOG(this, LogVestige, Error, "There is no save subsystem, so the title can't open.");
	}
	else if (Saves->ReturnToTitle())
	{
		return;
	}
	bLeaving = false;
	if (UVestigePauseMenuWidget* Menu = PauseMenu.Get())
	{
		Menu->SetIgnoringPresses(false);
	}
}

void AVestigeHUD::RequestQuitToDesktop()
{
	if (bLeaving || !PlayerOwner)
	{
		return;
	}
	bLeaving = true;
	VESTIGE_LOG(this, LogVestige, Log, "The player quit from the pause menu. Today isn't saved.");
	constexpr bool bIgnorePlatformRestrictions = false;
	UKismetSystemLibrary::QuitGame(this, PlayerOwner, EQuitPreference::Quit, bIgnorePlatformRestrictions);
}

void AVestigeHUD::ShowSettings()
{
	PushScreen(SettingsWidgetClass, SettingsScreen, EVestigeIdleHold::Settings, &UVestigeHudWidget::SetSettingsOpen);
}

void AVestigeHUD::FollowAbilitySystem()
{
	const APlayerState* PlayerState = PlayerOwner ? PlayerOwner->PlayerState.Get() : nullptr;
	AbilitySystem = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(PlayerState);
	if (UAbilitySystemComponent* CurrentAbilitySystem = AbilitySystem.Get())
	{
		for (const FGameplayAttribute& Attribute :
			{UVestigeStaminaSet::GetStaminaAttribute(), UVestigeStaminaSet::GetMaxStaminaAttribute()})
		{
			CurrentAbilitySystem->GetGameplayAttributeValueChangeDelegate(Attribute).AddWeakLambda(this,
				[this](const FOnAttributeChangeData&)
				{
					RefreshStamina();
				});
		}

		// The set decides when the player is out of stamina; the HUD follows its tag rather than judging the number itself.
		for (const FGameplayTag& Tag : {VestigeGameplayTags::State_OutOfStamina.GetTag(), VestigeGameplayTags::State_Exhausted.GetTag()})
		{
			CurrentAbilitySystem->RegisterGameplayTagEvent(Tag).AddWeakLambda(this,
				[this](const FGameplayTag, int32)
				{
					RefreshStamina();
				});
		}
	}
	RefreshStamina();
}

void AVestigeHUD::RefreshStamina()
{
	if (!HudWidget)
	{
		return;
	}

	const UAbilitySystemComponent* CurrentAbilitySystem = AbilitySystem.Get();
	if (!CurrentAbilitySystem || !CurrentAbilitySystem->HasAttributeSetForAttribute(UVestigeStaminaSet::GetStaminaAttribute()))
	{
		HudWidget->SetStamina(FText::GetEmpty(), 0, 0, false, false);
		return;
	}

	// Rounded up, so the HUD only shows 0 when the player is really out of stamina.
	const int32 Stamina = FMath::CeilToInt(CurrentAbilitySystem->GetNumericAttribute(UVestigeStaminaSet::GetStaminaAttribute()));
	const int32 MaxStamina = FMath::RoundToInt(CurrentAbilitySystem->GetNumericAttribute(UVestigeStaminaSet::GetMaxStaminaAttribute()));
	const bool bOutOfStamina = CurrentAbilitySystem->HasMatchingGameplayTag(VestigeGameplayTags::State_OutOfStamina);
	const bool bExhausted = CurrentAbilitySystem->HasMatchingGameplayTag(VestigeGameplayTags::State_Exhausted);
	FText Text = FText::FormatNamed(
		LOCTEXT("Stamina", "Stamina {Stamina} / {MaxStamina}"), TEXT("Stamina"), Stamina, TEXT("MaxStamina"), MaxStamina);
	HudWidget->SetStamina(Text, Stamina, MaxStamina, bOutOfStamina, bExhausted);
}

void AVestigeHUD::ShowFeedback(const FVestigeFeedbackReport& Report)
{
	const FVestigeFeedbackResponse* Response = FeedbackResponses ? FeedbackResponses->FindResponse(Report.Tag) : nullptr;
	if (!Response)
	{
		VESTIGE_LOG(this, LogVestigeFeedback, Warning, "{Responses} has no response to {Tag}, so the player sees nothing for it.",
			GetNameSafe(FeedbackResponses), Report.Tag.ToString());
		return;
	}

	if (Response->Sound)
	{
		// A game sound, not a UI sound: it pauses with the game (Systems.md, section 14).
		constexpr bool bIsUISound = false;
		VESTIGE_LOG(this, LogVestigeFeedback, Verbose, "Playing {Sound} for {Tag}.", GetNameSafe(Response->Sound), Report.Tag.ToString());
		UGameplayStatics::PlaySound2D(this, Response->Sound, 1.f, 1.f, 0.f, nullptr, nullptr, bIsUISound);
	}

	// An empty message is a deliberate choice to show nothing for that report.
	if (!Response->Message.IsEmpty())
	{
		ShowMessage(FeedbackResponses->FormatMessage(*Response, Report));
	}
}

void AVestigeHUD::ShowMessage(const FText& Message)
{
	const double Lifetime = UVestigeHudSettings::Get().GetMessageSeconds(Message.ToString().Len());
	Messages.Add({Message, GetWorld()->GetTimeSeconds(), Lifetime}, MaxMessages);
	MessagesChanged();
}

void AVestigeHUD::RemoveExpiredMessages()
{
	Messages.RemoveExpired(GetWorld()->GetTimeSeconds());
	MessagesChanged();
}

void AVestigeHUD::MessagesChanged()
{
	if (HudWidget)
	{
		HudWidget->ShowMessages(Messages.GetMessages());
	}

	// One timer for the first message to expire is enough, since it is set again each time the list changes.
	const TOptional<double> SecondsLeft = Messages.GetSecondsUntilNextExpiry(GetWorld()->GetTimeSeconds());
	if (!SecondsLeft.IsSet())
	{
		GetWorldTimerManager().ClearTimer(ExpireTimer);
		return;
	}

	// A timer with no time left would never fire, so it waits at least a frame.
	constexpr float MinimumWaitSeconds = 0.001f;
	GetWorldTimerManager().SetTimer(
		ExpireTimer, this, &AVestigeHUD::RemoveExpiredMessages, FMath::Max(MinimumWaitSeconds, static_cast<float>(SecondsLeft.GetValue())));
}

#undef LOCTEXT_NAMESPACE
