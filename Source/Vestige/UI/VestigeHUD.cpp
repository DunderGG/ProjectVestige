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
#include "CommonInputSubsystem.h"
#include "CommonInputTypeEnum.h"
#include "Content/VestigeCalendar.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeZoneData.h"
#include "Content/FarmCropData.h"
#include "Characters/VestigeConversationComponent.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Core/VestigeLog.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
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
#include "Player/VestigePlayerCharacter.h"
#include "Player/VestigePauseStateSource.h"
#include "Time/VestigeClockSubsystem.h"
#include "TimerManager.h"
#include "UI/VestigeBagWidget.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeDialogueWidget.h"
#include "UI/VestigeFeedbackResponses.h"
#include "UI/VestigeHudSettings.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeNavigationConfig.h"
#include "UI/VestigeSettingsWidget.h"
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

namespace VestigeHudHints
{
	FText Format(const FVestigeKeyHint& Hint)
	{
		return FText::FormatNamed(LOCTEXT("KeyHint", "[{Key}] {Action}"), TEXT("Key"), Hint.Key, TEXT("Action"), Hint.Action);
	}
}

AVestigeHUD::AVestigeHUD()
{
	// The camera is updated by the world before PostUpdateWork. The compass needs the final view for this frame.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	Voice = CreateDefaultSubobject<UVestigeVoiceComponent>(TEXT("Voice"));
}

void AVestigeHUD::BeginPlay()
{
	Super::BeginPlay();

	const UVestigeHudSettings& Settings = UVestigeHudSettings::Get();
	MaxMessages = Settings.GetMaxMessages();
	MessageSeconds = Settings.GetMessageSeconds();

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
	const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(World);
	const UVestigeZoneData* ResolvedZone = Catalog ? Catalog->Find<UVestigeZoneData>(ZoneId) : nullptr;
	if (!ResolvedZone)
	{
		VESTIGE_LOG(this, LogVestige, Error, "HUD zone {ZoneId} is missing from the content catalogue.", ZoneId.ToString());
	}
	else if (!ResolvedZone->MatchesMapPackage(World->GetOutermost()->GetName()))
	{
		VESTIGE_LOG(this, LogVestige, Error, "HUD zone {ZoneId} does not name this map.", ZoneId.ToString());
	}
	else
	{
		ZoneData = ResolvedZone;
	}
	if (!DialogueWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Dialogue Widget Class is set, so talks show no box. Set it on BP_HUD.");
	}
	if (!BagWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Bag Widget Class is set, so the bag key does nothing. Set it on BP_HUD.");
	}
	if (!SettingsWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Settings Widget Class is set, so the menu key does nothing. Set it on BP_HUD.");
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
	if (ZoneData)
	{
		Idle.Initialize(ZoneData->GetTips(), ZoneData->GetLoreNotes());
	}
	if (IVestigePauseStateSource* PauseSource = Cast<IVestigePauseStateSource>(PlayerOwner))
	{
		bIdlePaused = PlayerOwner->IsPaused();
		PauseSource->GetPauseStateChanged().AddUObject(this, &AVestigeHUD::HandlePauseChanged);
	}
	SetActorTickEnabled(Clock.IsValid() || ZoneData != nullptr);
	if (ZoneData)
	{
		RefreshCompass();
	}
	PlayerOwner->OnPossessedPawnChanged.AddDynamic(this, &AVestigeHUD::FollowPawn);
	FollowPawn(nullptr, PlayerOwner->GetPawn());
	FollowConversation();
	FollowAbilitySystem();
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
	GetWorldTimerManager().ClearTimer(IdleTimer);
	if (IVestigePauseStateSource* PauseSource = Cast<IVestigePauseStateSource>(PlayerOwner))
	{
		PauseSource->GetPauseStateChanged().RemoveAll(this);
	}
	if (PlayerOwner)
	{
		PlayerOwner->OnPossessedPawnChanged.RemoveDynamic(this, &AVestigeHUD::FollowPawn);
	}
	StopFollowingPawn();
	if (UVestigeBagWidget* BoundInstance = BoundBag.Get())
	{
		BoundInstance->OnActivated().RemoveAll(this);
		BoundInstance->OnDeactivated().RemoveAll(this);
	}
	BoundBag.Reset();
	Bag.Reset();
	if (UVestigeSettingsWidget* BoundInstance = BoundSettingsScreen.Get())
	{
		BoundInstance->OnActivated().RemoveAll(this);
		BoundInstance->OnDeactivated().RemoveAll(this);
	}
	BoundSettingsScreen.Reset();
	SettingsScreen.Reset();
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
		DateText = FormatDate(Today, CurrentClock->GetCalendar().GetSeasonName(Today));
		StatusDay = Today.Day;
	}
	StatusClockMinutes = VestigeHudClock::ToShownMinutes(CurrentClock->GetTimeOfDay());
	HudWidget->SetStatusText(FormatStatusLine(DateText, VestigeHudClock::Format(StatusClockMinutes)));
}

FText AVestigeHUD::FormatStatusLine(const FText& Date, const FText& Clock)
{
	return FText::FormatNamed(LOCTEXT("Status", "{Date}   {Clock}"), TEXT("Date"), Date, TEXT("Clock"), Clock);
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
	RefreshKeyHintsText();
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
	RefreshKeyHintsText();

	Interaction = NewPawn ? NewPawn->FindComponentByClass<UVestigeInteractionComponent>() : nullptr;
	if (UVestigeInteractionComponent* NewInteraction = Interaction.Get())
	{
		NewInteraction->OnFocusChanged.AddUObject(this, &AVestigeHUD::RefreshPromptText);
	}
	RefreshPromptText();

	Targeting = NewPawn ? NewPawn->FindComponentByClass<UFarmTargetingComponent>() : nullptr;
	if (UFarmTargetingComponent* NewTargeting = Targeting.Get())
	{
		NewTargeting->OnTargetTileChanged.AddUObject(this, &AVestigeHUD::FollowTargetFieldOf);
	}
	FollowTargetField();
}

void AVestigeHUD::StopFollowingPawn()
{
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
			NewField->OnTileChanged.AddUObject(this, &AVestigeHUD::RefreshTileTextIfTarget);
			NewField->OnTilesChanged.AddUObject(this, &AVestigeHUD::RefreshTileText);
		}
	}
	RefreshTileText();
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

void AVestigeHUD::RefreshTileTextIfTarget(const FIntPoint& Coordinates)
{
	const UFarmTargetingComponent* CurrentTargeting = Targeting.Get();
	const TOptional<FIntPoint> Target = CurrentTargeting ? CurrentTargeting->GetTargetTile() : TOptional<FIntPoint>();
	if (Target.IsSet() && Target.GetValue() == Coordinates)
	{
		RefreshTileText();
	}
}

void AVestigeHUD::RefreshTileText()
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
	bHasTarget = Focus != nullptr || Tile != nullptr;
	if (Focus && !bFocusedGrid)
	{
		FVestigeTargetCardView View;
		if (Focus->Implements<UVestigeInteractable>())
		{
			IVestigeInteractable::Execute_GetTargetCardInfo(
				Focus, CurrentInteraction->GetOwner(), CurrentInteraction->GetFocusedOption(), View.Name, View.Details);
		}
		if (View.Name.IsEmpty())
		{
			View.Details = LOCTEXT("TargetUnavailable", "Target details unavailable.");
		}
		else if (View.Details.IsEmpty())
		{
			View.Details = LOCTEXT("NoTargetDetails", "No further details.");
		}
		HudWidget->SetTargetCard(View);
	}
	else if (Tile)
	{
		FVestigeTargetCardView View;
		FormatTileTarget(*Tile, View);
		HudWidget->SetTargetCard(View);
		HudWidget->SetTileStatus(Tile->GetWaterLevel(), Tile->GetContamination());
	}
	else if (Focus)
	{
		FVestigeTargetCardView View;
		View.Name = LOCTEXT("FarmTile", "Farm tile");
		View.Details = LOCTEXT("NoTargetDetails", "No further details.");
		HudWidget->SetTargetCard(View);
	}
	UpdateIdleRotation();
}

void AVestigeHUD::FormatTileTarget(const FFarmTileState& Tile, FVestigeTargetCardView& View)
{
	View = FVestigeTargetCardView();
	const UFarmCropData* Crop = Tile.GetCrop();
	if (!Crop)
	{
		View.Name = Tile.GetState() == EFarmTileState::Grass ? LOCTEXT("Grass", "Grass") : LOCTEXT("Tilled", "Tilled soil");
		View.Details = FText::GetEmpty();
		return;
	}
	View.Name = Crop->GetDisplayName();
	if (Tile.IsWithered())
	{
		View.Details = LOCTEXT("Withered", "Withered");
		return;
	}
	if (Tile.IsRipe())
	{
		View.Details = LOCTEXT("Ready", "Ready to harvest");
		View.GrowthDays = Crop->GetDaysToMature();
		View.GrowthDaysToMature = Crop->GetDaysToMature();
		return;
	}
	View.GrowthDays = Tile.GetGrowthDays();
	View.GrowthDaysToMature = Crop->GetDaysToMature();
	const FFarmNextNightGrowth Growth = Tile.EvaluateNextNightGrowth();
	FText Tonight;
	switch (Growth.Result)
	{
	case EFarmNextNightGrowth::Blocked:
		Tonight = LOCTEXT("Blocked", "Cannot grow at this contamination");
		break;
	case EFarmNextNightGrowth::Dry:
		Tonight = LOCTEXT("DryTonight", "Dry — no growth tonight");
		break;
	case EFarmNextNightGrowth::Partial:
		Tonight =
			FText::FormatNamed(LOCTEXT("Partial", "No growth tonight — needs {Count} more watered {Count}|plural(one=night,other=nights)"),
				TEXT("Count"), FText::AsNumber(Growth.RemainingNights));
		break;
	case EFarmNextNightGrowth::Grows:
		Tonight = LOCTEXT("Grows", "Grows tonight");
		break;
	default:
		break;
	}
	View.Details = FText::FormatNamed(LOCTEXT("GrowthDetails", "Growth {Days}/{Max} · {Tonight}"), TEXT("Days"),
		FText::AsNumber(Tile.GetGrowthDays()), TEXT("Max"), FText::AsNumber(Crop->GetDaysToMature()), TEXT("Tonight"), Tonight);
}

void AVestigeHUD::UpdateIdleRotation()
{
	if (!HudWidget || bHasTarget)
	{
		GetWorldTimerManager().ClearTimer(IdleTimer);
		bShowingIdle = false;
		return;
	}
	if (!bShowingIdle)
	{
		HudWidget->SetIdleCardText(
			Idle.IsEmpty() ? LOCTEXT("FaceTarget", "Face an object or farm tile to see details.") : Idle.GetCurrentText());
		bShowingIdle = true;
	}
	if (Idle.IsEmpty() || bDialogueOpen || bBagOpen || bSettingsOpen || bIdlePaused)
	{
		GetWorldTimerManager().ClearTimer(IdleTimer);
	}
	else if (!GetWorldTimerManager().IsTimerActive(IdleTimer))
	{
		GetWorldTimerManager().SetTimer(IdleTimer, this, &AVestigeHUD::AdvanceIdle, UVestigeHudSettings::Get().GetIdleSeconds(), false);
	}
}

void AVestigeHUD::AdvanceIdle()
{
	GetWorldTimerManager().ClearTimer(IdleTimer);
	Idle.Advance();
	bShowingIdle = false;
	UpdateIdleRotation();
}

void AVestigeHUD::HandlePauseChanged(bool bPaused)
{
	bIdlePaused = bPaused;
	UpdateIdleRotation();
}

void AVestigeHUD::RefreshPromptText()
{
	RefreshTileText();
	if (!HudWidget)
	{
		return;
	}

	const UVestigeInteractionComponent* CurrentInteraction = Interaction.Get();
	const AVestigePlayerCharacter* CurrentFarmer = Farmer.Get();
	if (!CurrentInteraction || !CurrentFarmer || !CurrentInteraction->GetFocusedActor())
	{
		HudWidget->SetPromptText(FText::GetEmpty());
		return;
	}
	HudWidget->SetPromptText(
		VestigeHudHints::Format({CurrentFarmer->GetInteractKey(HintDevice), CurrentInteraction->GetFocusedOption().Text}));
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
	bDialogueOpen = true;
	UpdateIdleRotation();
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
	bDialogueOpen = false;
	UpdateIdleRotation();
	if (HudWidget)
	{
		HudWidget->SetTalking(false);
	}
}

void AVestigeHUD::ShowBag()
{
	// Pressed while the screen it pushed is still open (a key that arrives in the frame it opens): nothing more to push.
	const UVestigeBagWidget* OpenBag = Bag.Get();
	if (!Layout || !BagWidgetClass || (OpenBag && OpenBag->IsActivated()))
	{
		return;
	}
	Bag = Layout->PushToLayer(EVestigeUILayer::Menu, BagWidgetClass,
		[this](UVestigeBagWidget& Instance)
		{
			BindBag(Instance);
		});
}

void AVestigeHUD::BindBag(UVestigeBagWidget& Instance)
{
	// The stack pools its widgets, so the same instance comes back: it is bound the first time only, before its first activation.
	if (BoundBag.Get() == &Instance)
	{
		return;
	}
	if (UVestigeBagWidget* OldInstance = BoundBag.Get())
	{
		OldInstance->OnActivated().RemoveAll(this);
		OldInstance->OnDeactivated().RemoveAll(this);
	}
	Instance.OnActivated().AddUObject(this, &AVestigeHUD::ShowBagOpen);
	Instance.OnDeactivated().AddUObject(this, &AVestigeHUD::ShowBagClosed);
	BoundBag = &Instance;
}

void AVestigeHUD::ShowBagOpen()
{
	bBagOpen = true;
	UpdateIdleRotation();
	if (HudWidget)
	{
		HudWidget->SetBagOpen(true);
	}
}

void AVestigeHUD::ShowBagClosed()
{
	bBagOpen = false;
	UpdateIdleRotation();
	if (HudWidget)
	{
		HudWidget->SetBagOpen(false);
	}
}

void AVestigeHUD::ShowSettings()
{
	// Pressed while the screen it pushed is still open (a key that arrives in the frame it opens): nothing more to push.
	const UVestigeSettingsWidget* OpenSettings = SettingsScreen.Get();
	if (!Layout || !SettingsWidgetClass || (OpenSettings && OpenSettings->IsActivated()))
	{
		return;
	}
	SettingsScreen = Layout->PushToLayer(EVestigeUILayer::Menu, SettingsWidgetClass,
		[this](UVestigeSettingsWidget& Instance)
		{
			BindSettings(Instance);
		});
}

void AVestigeHUD::BindSettings(UVestigeSettingsWidget& Instance)
{
	// The stack pools its widgets, so the same instance comes back: it is bound the first time only, before its first activation.
	if (BoundSettingsScreen.Get() == &Instance)
	{
		return;
	}
	if (UVestigeSettingsWidget* OldInstance = BoundSettingsScreen.Get())
	{
		OldInstance->OnActivated().RemoveAll(this);
		OldInstance->OnDeactivated().RemoveAll(this);
	}
	Instance.OnActivated().AddUObject(this, &AVestigeHUD::ShowSettingsOpen);
	Instance.OnDeactivated().AddUObject(this, &AVestigeHUD::ShowSettingsClosed);
	BoundSettingsScreen = &Instance;
}

void AVestigeHUD::ShowSettingsOpen()
{
	bSettingsOpen = true;
	UpdateIdleRotation();
	if (HudWidget)
	{
		HudWidget->SetSettingsOpen(true);
	}
}

void AVestigeHUD::ShowSettingsClosed()
{
	bSettingsOpen = false;
	UpdateIdleRotation();
	if (HudWidget)
	{
		HudWidget->SetSettingsOpen(false);
	}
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

void AVestigeHUD::RefreshKeyHintsText()
{
	if (!HudWidget)
	{
		return;
	}

	const AVestigePlayerCharacter* CurrentFarmer = Farmer.Get();
	if (!CurrentFarmer)
	{
		HudWidget->SetKeyHintsText(FText::GetEmpty());
		return;
	}

	// The slots show the hotbar's keys; the hints are the other actions, set apart from each other.
	TArray<FText> Groups;
	for (const FVestigeKeyHint& Hint : CurrentFarmer->GetActionKeyHints(HintDevice))
	{
		Groups.Add(VestigeHudHints::Format(Hint));
	}
	HudWidget->SetKeyHintsText(FText::Join(FText::AsCultureInvariant(TEXT("\n")), Groups));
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
	Messages.Add(Message, GetWorld()->GetTimeSeconds(), MaxMessages);
	MessagesChanged();
}

void AVestigeHUD::RemoveExpiredMessages()
{
	Messages.RemoveExpired(GetWorld()->GetTimeSeconds(), MessageSeconds);
	MessagesChanged();
}

void AVestigeHUD::MessagesChanged()
{
	if (HudWidget)
	{
		HudWidget->ShowMessages(Messages.GetMessages(), MessageSeconds);
	}

	// Every message lives as long, so one timer for the oldest is enough; it is set again each time the list changes.
	const TOptional<double> SecondsLeft = Messages.GetSecondsUntilNextExpiry(GetWorld()->GetTimeSeconds(), MessageSeconds);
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
