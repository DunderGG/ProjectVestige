// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeHudWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/VestigeLog.h"
#include "Content/VestigeZoneData.h"
#include "Engine/AssetManager.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Slate/SceneViewport.h"
#include "UnrealClient.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeHotbarWidget.h"
#include "UI/VestigeHudMessageWidget.h"
#include "UI/VestigeHudMessages.h"

#define LOCTEXT_NAMESPACE "VestigeHudStatus"

namespace VestigeHudLayout
{
	/** The corner margin as a fraction of viewport width at both reference resolutions. */
	constexpr float CardMarginFraction = 0.01875f;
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

void UVestigeHudWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bStatusConstructed = true;
	LoadVignette();
	if (!WidgetTree)
	{
		return;
	}
	if (const UWidget* StatusCard = WidgetTree->FindWidget(TEXT("StatusCard")))
	{
		StatusCardSlot = Cast<UCanvasPanelSlot>(StatusCard->Slot);
	}
	if (const UWidget* TargetCard = WidgetTree->FindWidget(TEXT("TargetCard")))
	{
		TargetCardSlot = Cast<UCanvasPanelSlot>(TargetCard->Slot);
	}
	HotbarTray = WidgetTree->FindWidget(TEXT("HotbarTraySize"));
	ActionHintsPanel = WidgetTree->FindWidget(TEXT("ActionHintsPanel"));
	if (!StatusCardSlot.IsValid() && !TargetCardSlot.IsValid())
	{
		return;
	}
	ViewportResizedHandle = FViewport::ViewportResizedEvent.AddUObject(this, &UVestigeHudWidget::OnViewportResized);
	const UWorld* World = GetWorld();
	UGameViewportClient* ViewportClient = World ? World->GetGameViewport() : nullptr;
	if (ViewportClient)
	{
		FVector2D ViewportSize;
		ViewportClient->GetViewportSize(ViewportSize);
		UpdateCardMargins(ViewportSize.X, UWidgetLayoutLibrary::GetViewportScale(ViewportClient));
	}
}

void UVestigeHudWidget::NativeDestruct()
{
	bStatusConstructed = false;
	if (StaminaPulse)
	{
		QueueStopAnimation(StaminaPulse);
		StopAnimation(StaminaPulse);
	}
	if (StaminaLight)
	{
		StaminaLight->SetRenderOpacity(1.f);
	}
	bWasOutOfStamina = false;
	ReleaseVignette();
	FViewport::ViewportResizedEvent.Remove(ViewportResizedHandle);
	ViewportResizedHandle.Reset();
	StatusCardSlot.Reset();
	TargetCardSlot.Reset();
	HotbarTray.Reset();
	ActionHintsPanel.Reset();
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
	const FIntPoint ViewportSize = Viewport->GetSizeXY();
	UpdateCardMargins(ViewportSize.X, UWidgetLayoutLibrary::GetViewportScale(ViewportClient));
}

void UVestigeHudWidget::UpdateCardMargins(float ViewportWidth, float ViewportScale)
{
	if (ViewportWidth <= 0.f || ViewportScale <= 0.f)
	{
		return;
	}
	const float Margin = ViewportWidth * VestigeHudLayout::CardMarginFraction / ViewportScale;
	for (UCanvasPanelSlot* CardSlot : {StatusCardSlot.Get(), TargetCardSlot.Get()})
	{
		if (CardSlot)
		{
			FMargin Offsets = CardSlot->GetOffsets();
			// Shift both edges together so the card retains its quarter-viewport height.
			Offsets.Top = -Margin;
			Offsets.Bottom = Margin;
			CardSlot->SetOffsets(Offsets);
		}
	}
}

TOptional<FUIInputConfig> UVestigeHudWidget::GetDesiredInputConfig() const
{
	// Menu with no capture is Common UI's default config, which would take the input from the game.
	return FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently);
}

void UVestigeHudWidget::SetStatusText(const FText& Text)
{
	StatusText->SetText(Text);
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
		Compass->SetView(ViewYaw, PlayerScreenX, ViewportWidth);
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
		StaminaWarningText->SetText(LOCTEXT("NoStamina", "No stamina"));
		StaminaWarningText->SetColorAndOpacity(StaminaWarningColor);
		StaminaWarningText->SetVisibility(bOutOfStamina ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (ExhaustedText)
	{
		ExhaustedText->SetText(LOCTEXT("Exhausted", "Exhausted"));
		ExhaustedText->SetVisibility(bExhausted ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (StaminaLight)
	{
		StaminaLight->SetVisibility(bOutOfStamina ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (bOutOfStamina != bWasOutOfStamina)
	{
		bWasOutOfStamina = bOutOfStamina;
		if (bOutOfStamina)
		{
#if WITH_DEV_AUTOMATION_TESTS
			++StaminaPulseStarts;
#endif
			if (StaminaPulse)
			{
				// Coalesce a stop and re-entry in the same frame before the animation tick.
				QueuePlayAnimation(StaminaPulse);
			}
		}
		else
		{
			if (StaminaPulse)
			{
				QueueStopAnimation(StaminaPulse);
			}
			if (StaminaLight)
			{
				StaminaLight->SetRenderOpacity(1.f);
			}
		}
	}
	OnStaminaChanged(Stamina, MaxStamina, bOutOfStamina, bExhausted);
}

void UVestigeHudWidget::SetPromptText(const FText& Text)
{
	bPromptHasText = !Text.IsEmpty();
	PromptText->SetText(Text);
	ApplyPromptVisibility();
	OnPromptChanged(bPromptHasText);
}

void UVestigeHudWidget::ApplyPromptVisibility()
{
	const bool bShown = bPromptHasText && !bTalking && !bBagOpen && !bSettingsOpen;
	PromptBox->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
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

void UVestigeHudWidget::ApplyScreenVisibility()
{
	ApplyPromptVisibility();
	const bool bHidden = bTalking || bBagOpen || bSettingsOpen;
	KeyHintsText->SetVisibility(bHidden ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (UWidget* HintsPanel = ActionHintsPanel.Get())
	{
		HintsPanel->SetVisibility(bHidden ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (UWidget* Tray = HotbarTray.Get())
	{
		Tray->SetVisibility(bHidden ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (Hotbar)
	{
		Hotbar->SetVisibility(bHidden ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UVestigeHudWidget::SetKeyHintsText(const FText& Text)
{
	KeyHintsText->SetText(Text);
}

FText UVestigeHudWidget::FormatWater(int32 WaterLevel)
{
	if (WaterLevel <= 0)
	{
		return LOCTEXT("Dry", "Dry");
	}
	return FText::FormatNamed(LOCTEXT("WaterLevel", "Water {Level}"), TEXT("Level"), FText::AsNumber(WaterLevel));
}

void UVestigeHudWidget::SetTargetCardText(const FText& Name, const FText& Details)
{
	ClearTileStatus();
	if (TargetNameText)
	{
		TargetNameText->SetText(Name);
		TargetNameText->SetVisibility(Name.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (TargetDetailsText)
	{
		TargetDetailsText->SetText(Details);
		TargetDetailsText->SetVisibility(Details.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UVestigeHudWidget::SetIdleCardText(const FText& Text)
{
	SetTargetCardText(Text.IsEmpty() ? FText::GetEmpty() : LOCTEXT("FieldNotes", "Field notes"), Text);
}

FText UVestigeHudWidget::FormatContamination(int32 Contamination)
{
	if (Contamination <= 0)
	{
		return LOCTEXT("Clean", "Clean");
	}
	return Contamination == 1 ? LOCTEXT("LightContamination", "Light contamination") : LOCTEXT("HeavyContamination", "Heavy contamination");
}

void UVestigeHudWidget::SetTileStatus(int32 WaterLevel, int32 Contamination)
{
	if (WaterText)
	{
		WaterText->SetText(FormatWater(WaterLevel));
		WaterText->SetColorAndOpacity(WaterLevel > 0 ? FLinearColor(0.015f, 0.13f, 0.25f) : StaminaColor);
		WaterText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (TileText)
	{
		TileText->SetText(FormatContamination(Contamination));
		TileText->SetColorAndOpacity(Contamination > 0 ? FLinearColor(0.28f, 0.035f, 0.16f) : StaminaColor);
		TileText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UVestigeHudWidget::ClearTileStatus()
{
	for (UTextBlock* Label : {WaterText.Get(), TileText.Get()})
	{
		if (Label)
		{
			Label->SetText(FText::GetEmpty());
			Label->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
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

void UVestigeHudWidget::ShowMessages(const TArray<FVestigeHudMessage>& Messages, double Lifetime)
{
	AddMessageBoxes(Messages.Num());
	for (int32 Index = 0; Index < MessageBoxes.Num(); ++Index)
	{
		UVestigeHudMessageWidget* MessageBox = MessageBoxes[Index];
		if (Messages.IsValidIndex(Index))
		{
			MessageBox->ShowMessage(Messages[Index].Text, Messages[Index].StartTime, Lifetime);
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
