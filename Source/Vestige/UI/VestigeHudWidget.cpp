// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeHudWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/VestigeLog.h"
#include "Core/VestigeSettingsLocal.h"
#include "Content/VestigeZoneData.h"
#include "Engine/AssetManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Slate/SceneViewport.h"
#include "UnrealClient.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeFocusPromptWidget.h"
#include "UI/VestigeHotbarWidget.h"
#include "UI/VestigeHudMessageWidget.h"
#include "UI/VestigeHudMessages.h"
#include "UI/VestigeTargetCardWidget.h"
#include "UI/VestigeTuneNameWidget.h"

#define LOCTEXT_NAMESPACE "VestigeHudStatus"

namespace VestigeHudLayout
{
	/** The gap between the compass and the tune's name under it, in layout units. */
	constexpr float TuneNameGap = 8.f;
}

UVestigeHudWidget::UVestigeHudWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// The HUD never takes the mouse, and stays out of the hit-test grid. Internal, as UUserWidget's own constructor does,
	// so no visibility event fires on the class default object.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);

	// Common UI sets the visibility again when the stack activates it, to SelfHitTestInvisible unless told otherwise.
	bSetVisibilityOnActivated = true;
	ActivatedVisibility = ESlateVisibility::HitTestInvisible;

	// Left on (the default), though the HUD has no reply or button to focus (GetDesiredFocusTarget is null, so nothing takes the
	// focus from the game). Common UI's FindLeafmostActiveChild returns nothing for a widget without activation focus, so the HUD
	// would never become the leaf again and the Menu input config of a closed dialogue box would stay.
	bSupportsActivationFocus = true;
}

void UVestigeHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (StaminaWarningText)
	{
		StaminaWarningText->SetText(LOCTEXT("NoStamina", "No stamina"));
		StaminaWarningText->SetColorAndOpacity(StaminaWarningColor);
	}
	if (ExhaustedText)
	{
		ExhaustedText->SetText(LOCTEXT("Exhausted", "Exhausted"));
	}
	// Read once: NativeConstruct runs again whenever the Slate widget is rebuilt, by when the layout may have moved the slots.
	if (const UCanvasPanelSlot* NameSlot = TuneNameSize ? Cast<UCanvasPanelSlot>(TuneNameSize->Slot) : nullptr)
	{
		AuthoredTuneNameY = NameSlot->GetPosition().Y;
	}
	if (!StatusCardSize)
	{
		return;
	}
	if (const UCanvasPanelSlot* CardSlot = Cast<UCanvasPanelSlot>(StatusCardSize->Slot))
	{
		AuthoredCardY = CardSlot->GetPosition().Y;
	}
}

void UVestigeHudWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bStatusConstructed = true;
	UpdateStaminaPulse();
	LoadVignette();
	if (UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get())
	{
		ScaleSettings = Settings;
		Settings->OnUIScaleChanged().AddUObject(this, &UVestigeHudWidget::OnUIScaleChanged);
	}
	if (!WidgetTree)
	{
		return;
	}
	StatusCardSlot = Cast<UCanvasPanelSlot>(StatusCardSize->Slot);
	TargetCardSlot = Cast<UCanvasPanelSlot>(TargetCardSize->Slot);
	HotbarSlot = Cast<UCanvasPanelSlot>(HotbarSize->Slot);
	TuneNameSlot = TuneNameSize ? Cast<UCanvasPanelSlot>(TuneNameSize->Slot) : nullptr;
	if (Compass)
	{
		// The Blueprint sets the frame's size; the compass places its window and labels inside it.
		const UCanvasPanelSlot* CompassSlot = Cast<UCanvasPanelSlot>(Compass->Slot);
		CompassFrameWidth = CompassSlot ? CompassSlot->GetSize().X : 0.f;
	}
	const UCanvasPanelSlot* CardSlot = StatusCardSlot.Get();
	if (!CardSlot || !TargetCardSlot.IsValid() || !HotbarSlot.IsValid())
	{
		VESTIGE_LOG(this, LogVestige, Error, "The card and hotbar size boxes of {Class} must sit in the HUD's canvas panel.",
			GetClass()->GetName());
		return;
	}
	ViewportResizedHandle = FViewport::ViewportResizedEvent.AddUObject(this, &UVestigeHudWidget::OnViewportResized);
	RefreshCardLayout();
}

void UVestigeHudWidget::NativeDestruct()
{
	bStatusConstructed = false;
	UpdateStaminaPulse();
	if (StaminaPulse)
	{
		// The queued stop waits for an animation tick that a destroyed widget may not get.
		StopAnimation(StaminaPulse);
	}
	ReleaseVignette();
	if (UVestigeSettingsLocal* Settings = ScaleSettings.Get())
	{
		Settings->OnUIScaleChanged().RemoveAll(this);
	}
	ScaleSettings.Reset();
	FViewport::ViewportResizedEvent.Remove(ViewportResizedHandle);
	ViewportResizedHandle.Reset();
	StatusCardSlot.Reset();
	TargetCardSlot.Reset();
	HotbarSlot.Reset();
	TuneNameSlot.Reset();
	CompassFrameWidth = 0.f;
	Super::NativeDestruct();
}

void UVestigeHudWidget::OnViewportResized(FViewport* Viewport, uint32)
{
	const UWorld* World = GetWorld();
	const UGameViewportClient* ViewportClient = World ? World->GetGameViewport() : nullptr;
	if (!ViewportClient || ViewportClient->Viewport != Viewport)
	{
		return;
	}
	RefreshCardLayout();
}

void UVestigeHudWidget::OnUIScaleChanged(int32)
{
	RefreshCardLayout();
}

void UVestigeHudWidget::RefreshCardLayout()
{
	const UWorld* World = GetWorld();
	UGameViewportClient* ViewportClient = World ? World->GetGameViewport() : nullptr;
	if (!ViewportClient)
	{
		return;
	}
	FVector2D ViewportSize;
	ViewportClient->GetViewportSize(ViewportSize);
	const float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(ViewportClient);
	if (ViewportScale > 0.f)
	{
		UpdateCardLayout(ViewportSize / ViewportScale);
	}
}

void UVestigeHudWidget::UpdateCardLayout(FVector2D ViewportSizeInLayoutUnits)
{
	UCanvasPanelSlot* StatusSlot = StatusCardSlot.Get();
	UCanvasPanelSlot* TargetSlot = TargetCardSlot.Get();
	const UCanvasPanelSlot* TraySlot = HotbarSlot.Get();
	if (!StatusSlot || !TargetSlot || !TraySlot || !FMath::IsFinite(ViewportSizeInLayoutUnits.X) || ViewportSizeInLayoutUnits.X <= 0.f)
	{
		return;
	}
	// Everything is read from what WBP_Hud authors, in layout units: a card's width, the margin its slot keeps from the edge, the tray's
	// size and its own bottom margin. The cards go beside the tray when both fit across the viewport, and above it when they don't.
	const float Margin = FMath::Abs(StatusSlot->GetPosition().X);
	const float WidthNeeded = 2.f * (StatusCardSize->GetWidthOverride() + Margin) + HotbarSize->GetWidthOverride();
	const bool bAboveHotbar = WidthNeeded > ViewportSizeInLayoutUnits.X;
	const float Raise = bAboveHotbar ? HotbarSize->GetHeightOverride() + FMath::Abs(TraySlot->GetPosition().Y) : 0.f;
	for (UCanvasPanelSlot* CardSlot : {StatusSlot, TargetSlot})
	{
		FVector2D Position = CardSlot->GetPosition();
		Position.Y = AuthoredCardY - Raise;
		CardSlot->SetPosition(Position);
	}
	UpdateTuneNamePlace(ViewportSizeInLayoutUnits.X);
}

void UVestigeHudWidget::UpdateTuneNamePlace(float ViewportWidthInLayoutUnits)
{
	UCanvasPanelSlot* NameSlot = TuneNameSlot.Get();
	if (!NameSlot)
	{
		return;
	}
	FVector2D Position = NameSlot->GetPosition();
	const float WidthNeeded = TuneNameSize->GetWidthOverride() + FMath::Abs(Position.X);
	const bool bFitsBesideCompass = (ViewportWidthInLayoutUnits - CompassFrameWidth) / 2.f >= WidthNeeded;
	bTuneNameUnderCompass = !bFitsBesideCompass;
	Position.Y = bFitsBesideCompass ? AuthoredTuneNameY : GetCompassBottom() + VestigeHudLayout::TuneNameGap;
	NameSlot->SetPosition(Position);
}

float UVestigeHudWidget::GetCompassBottom() const
{
	const UCanvasPanelSlot* CompassSlot = Compass ? Cast<UCanvasPanelSlot>(Compass->Slot) : nullptr;
	return CompassSlot ? CompassSlot->GetPosition().Y + CompassSlot->GetSize().Y : 0.f;
}

FBox2D UVestigeHudWidget::GetPromptArea(const FVector2D& ViewportSizeInLayoutUnits) const
{
	const UCanvasPanelSlot* StatusSlot = StatusCardSlot.Get();
	const double SideMargin = StatusSlot ? FMath::Abs(StatusSlot->GetPosition().X) : 0.0;
	double Top = GetCompassBottom();
	const UCanvasPanelSlot* NameSlot = TuneNameSlot.Get();
	if (bTuneNameUnderCompass && NameSlot && TuneName && TuneName->GetVisibility() != ESlateVisibility::Collapsed)
	{
		Top = NameSlot->GetPosition().Y + TuneNameSize->GetDesiredSize().Y;
	}

	// The cards and the tray stand on the screen's lower edge and grow upward, so their heights now say how far up they reach.
	double Bottom = ViewportSizeInLayoutUnits.Y;
	const TPair<const UCanvasPanelSlot*, const UWidget*> LowerParts[] = {
		{StatusSlot, StatusCardSize}, {TargetCardSlot.Get(), TargetCardSize}, {HotbarSlot.Get(), HotbarSize}};
	for (const TPair<const UCanvasPanelSlot*, const UWidget*>& Part : LowerParts)
	{
		if (Part.Key)
		{
			Bottom = FMath::Min(Bottom, ViewportSizeInLayoutUnits.Y + Part.Key->GetPosition().Y - Part.Value->GetDesiredSize().Y);
		}
	}
	return FBox2D(FVector2D(SideMargin, Top), FVector2D(ViewportSizeInLayoutUnits.X - SideMargin, Bottom));
}

TOptional<FUIInputConfig> UVestigeHudWidget::GetDesiredInputConfig() const
{
	// Menu with no capture is Common UI's default config, which would take the input from the game.
	return FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently);
}

void UVestigeHudWidget::SetDateText(const FText& Text)
{
	StatusText->SetText(Text);
}

void UVestigeHudWidget::SetClockText(const FText& Text)
{
	ClockText->SetText(Text);
}

void UVestigeHudWidget::SetCompassZone(const UVestigeZoneData* Zone)
{
	if (Compass)
	{
		Compass->SetZone(Zone);
	}
}

void UVestigeHudWidget::SetCompassView(float ViewYaw, float PlayerScreenX, float ViewportWidth)
{
	if (Compass)
	{
		Compass->SetView(ViewYaw, PlayerScreenX, ViewportWidth, CompassFrameWidth);
	}
}

void UVestigeHudWidget::SetCompassAvailable(bool bAvailable)
{
	if (Compass)
	{
		Compass->SetAvailable(bAvailable);
	}
}

void UVestigeHudWidget::SetStamina(const FText& Text, int32 Stamina, int32 MaxStamina, bool bOutOfStamina, bool bExhausted)
{
	StaminaText->SetText(Text);
	StaminaText->SetColorAndOpacity(bOutOfStamina ? StaminaWarningColor : StaminaColor);
	if (StaminaMeter)
	{
		StaminaMeter->SetPercent(MaxStamina > 0 ? FMath::Clamp(float(Stamina) / MaxStamina, 0.f, 1.f) : 0.f);
	}
	if (StaminaWarningText)
	{
		StaminaWarningText->SetVisibility(bOutOfStamina ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (ExhaustedText)
	{
		ExhaustedText->SetVisibility(bExhausted ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	bIsOutOfStamina = bOutOfStamina;
	UpdateStaminaPulse();
	OnStaminaChanged(Stamina, MaxStamina, bOutOfStamina, bExhausted);
}

void UVestigeHudWidget::UpdateStaminaPulse()
{
	const bool bShouldPulse = bStatusConstructed && bIsOutOfStamina;
	if (bShouldPulse == bStaminaPulsing)
	{
		return;
	}
	bStaminaPulsing = bShouldPulse;

	// Queued, so a stop and a start in the same frame leave only the last one for the animation tick.
	if (bShouldPulse)
	{
#if WITH_DEV_AUTOMATION_TESTS
		++StaminaPulseStarts;
#endif
		constexpr int32 LoopUntilStopped = 0;
		QueuePlayAnimation(StaminaPulse, 0.f, LoopUntilStopped);
		return;
	}
	QueueStopAnimation(StaminaPulse);
	if (StaminaLight)
	{
		StaminaLight->SetRenderOpacity(1.f);
	}
}

void UVestigeHudWidget::SetPrompt(const FVestigeKeyHint& Hint, const FVestigeKeyHint& StepHint)
{
	FocusPrompt->SetPrompt(Hint, StepHint);
	OnPromptChanged(!Hint.Key.IsEmpty() || !Hint.Action.IsEmpty());
}

void UVestigeHudWidget::SetTalking(bool bInTalking)
{
	bTalking = bInTalking;
	ApplyScreenVisibility();
	OnTalkingChanged(bTalking);
}

void UVestigeHudWidget::SetBagOpen(bool bInBagOpen)
{
	bBagOpen = bInBagOpen;
	ApplyScreenVisibility();
	OnBagOpenChanged(bBagOpen);
}

void UVestigeHudWidget::SetSettingsOpen(bool bInSettingsOpen)
{
	bSettingsOpen = bInSettingsOpen;
	ApplyScreenVisibility();
	OnSettingsOpenChanged(bSettingsOpen);
}

void UVestigeHudWidget::SetPauseMenuOpen(bool bInPauseMenuOpen)
{
	bPauseMenuOpen = bInPauseMenuOpen;
	ApplyScreenVisibility();
	OnPauseMenuOpenChanged(bPauseMenuOpen);
}

void UVestigeHudWidget::ApplyScreenVisibility()
{
	const bool bHidden = bTalking || bBagOpen || bSettingsOpen || bPauseMenuOpen;
	if (Hotbar)
	{
		Hotbar->SetVisibility(bHidden ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	// The dialogue box reaches over both cards, and the clock is held during a talk, so they have nothing new to say.
	const ESlateVisibility CardVisibility = bTalking ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible;
	StatusCardSize->SetVisibility(CardVisibility);
	TargetCardSize->SetVisibility(CardVisibility);
	if (TuneName)
	{
		TuneName->SetScreenOpen(bHidden);
	}
}

void UVestigeHudWidget::SetTargetCard(const FVestigeTargetCardView& View)
{
	TargetCard->SetCard(View);
}

void UVestigeHudWidget::SetIdleCardText(const FText& Text)
{
	TargetCard->SetIdleText(Text);
}

void UVestigeHudWidget::SetStatusZone(const UVestigeZoneData* Zone)
{
	const FSoftObjectPath NewPath = Zone ? Zone->GetLevelVignette().ToSoftObjectPath() : FSoftObjectPath();
	if (VignettePath == NewPath)
	{
		return;
	}
	ReleaseVignette();
	VignettePath = NewPath;
	if (bStatusConstructed)
	{
		LoadVignette();
	}
}

void UVestigeHudWidget::LoadVignette()
{
	if (!VignettePath.IsNull() && ZoneVignette)
	{
		VignetteHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
			VignettePath, FStreamableDelegate::CreateUObject(this, &UVestigeHudWidget::OnVignetteLoaded, VignettePath));
	}
}

void UVestigeHudWidget::ReleaseVignette()
{
	if (VignetteHandle.IsValid())
	{
		VignetteHandle->CancelHandle();
		VignetteHandle.Reset();
	}
	if (ZoneVignette)
	{
		ZoneVignette->SetVisibility(ESlateVisibility::Collapsed);
		ZoneVignette->SetBrushFromTexture(nullptr);
	}
}

void UVestigeHudWidget::OnVignetteLoaded(FSoftObjectPath LoadedPath)
{
	if (!bStatusConstructed || LoadedPath != VignettePath || !ZoneVignette)
	{
		return;
	}
	if (UTexture2D* Texture = Cast<UTexture2D>(LoadedPath.ResolveObject()))
	{
		ZoneVignette->SetBrushFromTexture(Texture);
		ZoneVignette->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UVestigeHudWidget::ShowMessages(const TArray<FVestigeHudMessage>& Messages)
{
	AddMessageBoxes(Messages.Num());
	for (int32 Index = 0; Index < MessageBoxes.Num(); ++Index)
	{
		UVestigeHudMessageWidget* MessageBox = MessageBoxes[Index];
		if (Messages.IsValidIndex(Index))
		{
			const FVestigeHudMessage& Message = Messages[Index];
			MessageBox->ShowMessage(Message.Text, Message.StartTime, Message.Lifetime);
		}
		else
		{
			MessageBox->Hide();
		}
	}
}

void UVestigeHudWidget::AddMessageBoxes(int32 Count)
{
	if (MessageBoxes.Num() >= Count)
	{
		return;
	}
	if (!MessageWidgetClass)
	{
		VESTIGE_LOG(this, LogVestige, Error, "No Message Widget Class is set on {Class}, so it can't show feedback messages.",
			GetClass()->GetName());
		return;
	}

	while (MessageBoxes.Num() < Count)
	{
		UVestigeHudMessageWidget* MessageBox = CreateWidget<UVestigeHudMessageWidget>(this, MessageWidgetClass);
		if (!MessageBox)
		{
			return;
		}
		if (UVerticalBoxSlot* BoxSlot = MessageList->AddChildToVerticalBox(MessageBox))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, MessageBoxes.IsEmpty() ? 0.f : MessageSpacing, 0.f, 0.f));
		}
		MessageBoxes.Add(MessageBox);
	}
}

#undef LOCTEXT_NAMESPACE
