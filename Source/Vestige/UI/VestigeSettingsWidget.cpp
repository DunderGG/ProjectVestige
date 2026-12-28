// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeSettingsWidget.h"

#include "Algo/IndexOf.h"
#include "AnalogSlider.h"
#include "CommonInputSubsystem.h"
#include "CommonInputTypeEnum.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/VestigeSettingsLocal.h"
#include "Core/VestigeSettingsLog.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Input/CommonUIInputTypes.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Layout/WidgetPath.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeScreenFocus.h"
#include "UI/VestigeSettingButton.h"
#include "UI/VestigeSettingRow.h"

#define LOCTEXT_NAMESPACE "VestigeSettingsWidget"

namespace VestigeSettingRows
{
	/** Volumes step in tenths. */
	constexpr int32 VolumeStepPercent = 10;
	constexpr int32 VolumeOptionCount = VestigeVolume::MaxPercent / VolumeStepPercent + 1;

	/** The window modes in the order of their row's options. */
	constexpr EWindowMode::Type WindowModes[] = {EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed};

	/** The On option of a row that is either Off or On. */
	constexpr int32 OnOption = 1;

	TArray<FText> MakeSwitchOptions()
	{
		return {LOCTEXT("Off", "Off"), LOCTEXT("On", "On")};
	}

	int32 GetSwitchOption(bool bOn)
	{
		return bOn ? OnOption : 0;
	}

	bool IsVolume(EVestigeSettingRowId Id)
	{
		return Id <= EVestigeSettingRowId::VoiceVolume;
	}

	/** The volume category a volume row sets. The first four rows are the categories in order. */
	EVestigeVolumeCategory GetCategory(EVestigeSettingRowId Id)
	{
		return VestigeVolume::Categories[static_cast<int32>(Id)];
	}

	TArray<FText> MakeVolumeOptions()
	{
		TArray<FText> Options;
		for (int32 Step = 0; Step < VolumeOptionCount; ++Step)
		{
			Options.Add(FText::AsPercent(static_cast<double>(Step * VolumeStepPercent) / VestigeVolume::MaxPercent));
		}
		return Options;
	}

	FText MakeResolutionText(FIntPoint Resolution)
	{
		return FText::FormatNamed(LOCTEXT("Resolution", "{Width} × {Height}"), TEXT("Width"),
			FText::AsNumber(Resolution.X, &FNumberFormattingOptions::DefaultNoGrouping()), TEXT("Height"),
			FText::AsNumber(Resolution.Y, &FNumberFormattingOptions::DefaultNoGrouping()));
	}

	FText GetLabel(EVestigeSettingRowId Id)
	{
		switch (Id)
		{
		case EVestigeSettingRowId::MasterVolume:
			return LOCTEXT("MasterVolume", "Master volume");
		case EVestigeSettingRowId::MusicVolume:
			return LOCTEXT("MusicVolume", "Music volume");
		case EVestigeSettingRowId::EffectsVolume:
			return LOCTEXT("EffectsVolume", "Effects volume");
		case EVestigeSettingRowId::VoiceVolume:
			return LOCTEXT("VoiceVolume", "Voice volume");
		case EVestigeSettingRowId::Quality:
			return LOCTEXT("Quality", "Graphics quality");
		case EVestigeSettingRowId::WindowMode:
			return LOCTEXT("WindowMode", "Window mode");
		case EVestigeSettingRowId::Resolution:
			return LOCTEXT("ResolutionLabel", "Resolution");
		case EVestigeSettingRowId::VSync:
			return LOCTEXT("VSync", "V-sync");
		case EVestigeSettingRowId::ReducedMotion:
			return LOCTEXT("ReducedMotion", "Reduced motion");
		case EVestigeSettingRowId::Count:
			break;
		}
		return FText::GetEmpty();
	}

	/** Down from Upper goes to Lower, and Up from Lower goes to Upper. */
	void LinkVertically(UWidget& Upper, UWidget& Lower)
	{
		Upper.SetNavigationRuleExplicit(EUINavigation::Down, &Lower);
		Lower.SetNavigationRuleExplicit(EUINavigation::Up, &Upper);
	}
}

UVestigeSettingsWidget::UVestigeSettingsWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// Above every context the pawn applies, or the pawn's actions would keep the keys they share with the screen (Systems.md, section 6).
	InputMappingPriority = VestigeUI::ScreenInputMappingPriority;
}

TOptional<FUIInputConfig> UVestigeSettingsWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

void UVestigeSettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	TitleText->SetText(LOCTEXT("Title", "Settings"));
	ApplyButton->SetLabel(LOCTEXT("Apply", "Apply"));
	KeepButton->SetLabel(LOCTEXT("Keep", "Keep"));
	RevertButton->SetLabel(LOCTEXT("Revert", "Revert"));
	ApplyButton->OnClicked().AddUObject(this, &UVestigeSettingsWidget::PressApply);
	KeepButton->OnClicked().AddUObject(this, &UVestigeSettingsWidget::PressKeep);
	RevertButton->OnClicked().AddUObject(this, &UVestigeSettingsWidget::PressRevert);
	if (UIScaleSlider && UIScaleText && ResetUIScaleButton)
	{
		UIScaleSlider->SetStepSize(1.f / ((VestigeUIScale::MaxPercent - VestigeUIScale::MinPercent) / VestigeUIScale::StepPercent));
		UnfocusedHandleColor = UIScaleSlider->GetSliderHandleColor();
		UIScaleSlider->OnValueChanged.AddDynamic(this, &UVestigeSettingsWidget::HandleUIScaleChanged);
		ResetUIScaleButton->SetLabel(LOCTEXT("ResetUIScale", "Reset UI scale"));
		ResetUIScaleButton->OnClicked().AddUObject(this, &UVestigeSettingsWidget::ResetUIScale);
	}
	else
	{
		VESTIGE_LOG(this, LogVestigeSettings, Error, "UI scale controls are missing on {Class}.", GetClass()->GetName());
	}
	if (BackButton)
	{
		BackButton->SetLabel(LOCTEXT("Back", "Back"));
		BackButton->OnClicked().AddUObject(this, &UVestigeSettingsWidget::PressClose);
	}
	else
	{
		VESTIGE_LOG(this, LogVestigeSettings, Error, "The Back button is missing on {Class}.", GetClass()->GetName());
	}
	ConfirmPanel->SetVisibility(ESlateVisibility::Collapsed);

	if (!CloseAction || !BackAction || !ApplyAction)
	{
		VESTIGE_LOG(this, LogVestigeSettings, Error,
			"Close Action, Back Action or Apply Action isn't set on {Class}, so the settings have no keys.", GetClass()->GetName());
		return;
	}

	// Not shown in an action bar: the screen has its own hint line. Not a back handler either, as the bag isn't.
	constexpr bool bShowInActionBar = false;
	RegisterUIActionBinding(
		FBindUIActionArgs(CloseAction.Get(), bShowInActionBar, FSimpleDelegate::CreateUObject(this, &UVestigeSettingsWidget::PressClose)));
	RegisterUIActionBinding(
		FBindUIActionArgs(BackAction.Get(), bShowInActionBar, FSimpleDelegate::CreateUObject(this, &UVestigeSettingsWidget::PressClose)));
	RegisterUIActionBinding(
		FBindUIActionArgs(ApplyAction.Get(), bShowInActionBar, FSimpleDelegate::CreateUObject(this, &UVestigeSettingsWidget::PressApply)));
}

UVestigeSettingsLocal* UVestigeSettingsWidget::FindSettings() const
{
#if WITH_DEV_AUTOMATION_TESTS
	if (UVestigeSettingsLocal* ForTests = SettingsForTests.Get())
	{
		return ForTests;
	}
#endif
	return UVestigeSettingsLocal::Get();
}

void UVestigeSettingsWidget::NativeOnActivated()
{
	UVestigeSettingsLocal* Found = FindSettings();
	if (!Found)
	{
		Super::NativeOnActivated();
		VESTIGE_LOG(this, LogVestigeSettings, Error, "The engine's user settings aren't UVestigeSettingsLocal, so the settings close.");
		DeactivateWidget();
		return;
	}
	ActiveSettings = Found;

	if (const APlayerController* Controller = GetOwningPlayer())
	{
		if (UCommonInputSubsystem* InputMethod = UCommonInputSubsystem::Get(Controller->GetLocalPlayer()))
		{
			HintDevice = VestigeKeyHints::GetHintDevice(InputMethod->GetCurrentInputType());
			InputMethod->OnInputMethodChangedNative.AddUObject(this, &UVestigeSettingsWidget::UpdateHintDevice);
		}
	}

	bConfirming = false;
	bFocusWindowMode = false;
	ConfirmPanel->SetVisibility(ESlateVisibility::Collapsed);
	RowList->SetIsEnabled(true);
	if (UIScaleSlider && ResetUIScaleButton)
	{
		UIScaleSlider->SetIsEnabled(true);
		ResetUIScaleButton->SetIsEnabled(true);
	}

	BuildRows();
	ShowUIScaleFocus(false);
	ReadPendingDisplay();
	RefreshRows();
	HeldClock.Hold(*this, VestigeSettings::ClockHold);

	// Last: Common UI asks for the desired focus target while Super broadcasts OnActivated(), and the rows exist by now.
	Super::NativeOnActivated();
}

void UVestigeSettingsWidget::NativeOnDeactivated()
{
	// A confirm that is up reverts before the save, so the file never holds an unconfirmed mode.
	FTSTicker::RemoveTicker(ConfirmTicker);
	ConfirmTicker.Reset();
	bConfirming = false;
	bFocusWindowMode = false;
	if (UVestigeSettingsLocal* Followed = ActiveSettings.Get())
	{
		Followed->RevertDisplay();
		Followed->SaveSettings();
	}
	ConfirmPanel->SetVisibility(ESlateVisibility::Collapsed);
	RowList->SetIsEnabled(true);
	if (UIScaleSlider && ResetUIScaleButton)
	{
		UIScaleSlider->SetIsEnabled(true);
		ResetUIScaleButton->SetIsEnabled(true);
	}
	ActiveSettings.Reset();
	if (const APlayerController* Controller = GetOwningPlayer())
	{
		if (UCommonInputSubsystem* InputMethod = UCommonInputSubsystem::Get(Controller->GetLocalPlayer()))
		{
			InputMethod->OnInputMethodChangedNative.RemoveAll(this);
		}
	}

	// Common UI's NativeDestruct deactivates a screen torn down while open, so the hold never outlives the screen.
	HeldClock.Release();
	Super::NativeOnDeactivated();
}

UWidget* UVestigeSettingsWidget::NativeGetDesiredFocusTarget() const
{
	if (bConfirming)
	{
		return KeepButton;
	}

	const int32 WindowModeIndex = static_cast<int32>(EVestigeSettingRowId::WindowMode);
	if (bFocusWindowMode && Rows.IsValidIndex(WindowModeIndex))
	{
		return Rows[WindowModeIndex];
	}
	return Rows.IsEmpty() ? nullptr : Rows[0].Get();
}

FReply UVestigeSettingsWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return VestigeUI::KeepScreenFocus(*this, InMouseEvent);
}

void UVestigeSettingsWidget::NativeOnFocusChanging(
	const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent)
{
	Super::NativeOnFocusChanging(PreviousFocusPath, NewWidgetPath, InFocusEvent);

	// Slate tells every widget on the old path and the new one, so the screen hears each move onto the slider and off it.
	const TSharedPtr<SWidget> Slider = UIScaleSlider ? UIScaleSlider->GetCachedWidget() : nullptr;
	ShowUIScaleFocus(Slider && NewWidgetPath.ContainsWidget(Slider.Get()));
}

void UVestigeSettingsWidget::BuildRows()
{
	if (!Rows.IsEmpty())
	{
		return;
	}
	if (!RowClass)
	{
		VESTIGE_LOG(
			this, LogVestigeSettings, Error, "Row Class isn't set on {Class}, so the settings show no rows.", GetClass()->GetName());
		return;
	}

	const FMargin Spacing(0.f, RowSpacing * 0.5f);
	for (int32 Index = 0; Index < static_cast<int32>(EVestigeSettingRowId::Count); ++Index)
	{
		UVestigeSettingRow* Row = CreateWidget<UVestigeSettingRow>(this, RowClass);
		if (!Row)
		{
			continue;
		}
		Row->OnRowChanged.AddUObject(this, &UVestigeSettingsWidget::HandleRowChanged);
		if (UVerticalBoxSlot* BoxSlot = RowList->AddChildToVerticalBox(Row))
		{
			BoxSlot->SetPadding(Spacing);
		}
		Rows.Add(Row);
	}
	ConfigureScaleNavigation();
}

void UVestigeSettingsWidget::ConfigureScaleNavigation()
{
	const int32 VSyncIndex = static_cast<int32>(EVestigeSettingRowId::VSync);
	const int32 ReducedMotionIndex = static_cast<int32>(EVestigeSettingRowId::ReducedMotion);
	if (!Rows.IsValidIndex(VSyncIndex) || !Rows.IsValidIndex(ReducedMotionIndex) || !UIScaleSlider || !ResetUIScaleButton)
	{
		return;
	}

	// The scroll box can clip the next control before Slate's geometric navigation finds it.
	// Explicit links let focus move there and the scroll box bring it into view.
	UVestigeSettingRow& ReducedMotionRow = *Rows[ReducedMotionIndex];
	VestigeSettingRows::LinkVertically(*Rows[VSyncIndex], ReducedMotionRow);
	VestigeSettingRows::LinkVertically(ReducedMotionRow, *UIScaleSlider);
	VestigeSettingRows::LinkVertically(*UIScaleSlider, *ResetUIScaleButton);
	ApplyButton->SetNavigationRuleExplicit(EUINavigation::Up, ResetUIScaleButton);
	if (BackButton)
	{
		BackButton->SetNavigationRuleExplicit(EUINavigation::Up, ResetUIScaleButton);
	}
}

void UVestigeSettingsWidget::RefreshRows()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeSettingsWidget::RefreshRows);

	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		RefreshRow(static_cast<EVestigeSettingRowId>(Index));
	}
	RefreshUIScale();
	RefreshButtons();
	RefreshHint();
}

void UVestigeSettingsWidget::RefreshUIScale()
{
	const UVestigeSettingsLocal* Current = ActiveSettings.Get();
	if (!Current || !UIScaleSlider || !UIScaleText)
	{
		return;
	}
	const int32 Percent = Current->GetUIScalePercent();
	TGuardValue<bool> Guard(bRefreshingUIScale, true);
	UIScaleSlider->SetValue(float(Percent - VestigeUIScale::MinPercent) / (VestigeUIScale::MaxPercent - VestigeUIScale::MinPercent));
	UIScaleText->SetText(FText::FormatNamed(LOCTEXT("UIScale", "UI scale: {Scale}"), TEXT("Scale"), FText::AsPercent(Percent / 100.f)));
}

void UVestigeSettingsWidget::ShowUIScaleFocus(bool bFocused)
{
	const UVestigeSettingRow* RowLook = RowClass ? RowClass.GetDefaultObject() : nullptr;
	if (UIScaleHighlight && UIScaleSlider && RowLook)
	{
		UIScaleHighlight->SetBrushColor(RowLook->GetHighlightColor(bFocused));
		UIScaleSlider->SetSliderHandleColor(bFocused ? FocusedHandleColor : UnfocusedHandleColor);
	}
}

void UVestigeSettingsWidget::HandleUIScaleChanged(float Value)
{
	if (bRefreshingUIScale || bConfirming)
	{
		return;
	}
	if (UVestigeSettingsLocal* Current = ActiveSettings.Get())
	{
		const float Percent =
			VestigeUIScale::MinPercent + FMath::Clamp(Value, 0.f, 1.f) * (VestigeUIScale::MaxPercent - VestigeUIScale::MinPercent);
		Current->SetUIScalePercent(FMath::RoundToInt(Percent));
		RefreshUIScale();
	}
}

void UVestigeSettingsWidget::ResetUIScale()
{
	if (!bConfirming)
	{
		if (UVestigeSettingsLocal* Current = ActiveSettings.Get())
		{
			Current->ResetUIScale();
			RefreshUIScale();
		}
	}
}

void UVestigeSettingsWidget::RefreshRow(EVestigeSettingRowId Id)
{
	const UVestigeSettingsLocal* Current = ActiveSettings.Get();
	const int32 Index = static_cast<int32>(Id);
	if (!Current || !Rows.IsValidIndex(Index))
	{
		return;
	}

	UVestigeSettingRow& Row = *Rows[Index];
	const FText Label = VestigeSettingRows::GetLabel(Id);
	constexpr bool bEnabled = true;
	if (VestigeSettingRows::IsVolume(Id))
	{
		// A value off the step is shown rounded, and the first step snaps it.
		const int32 Percent = Current->GetVolumePercent(VestigeSettingRows::GetCategory(Id));
		Row.SetupRow(Index, Label, VestigeSettingRows::MakeVolumeOptions(),
			FMath::RoundToInt(static_cast<float>(Percent) / VestigeSettingRows::VolumeStepPercent), bEnabled);
		return;
	}

	switch (Id)
	{
	case EVestigeSettingRowId::Quality:
	{
		const TArray<FText> Options = {LOCTEXT("QualityLow", "Low"), LOCTEXT("QualityMedium", "Medium"), LOCTEXT("QualityHigh", "High"),
			LOCTEXT("QualityEpic", "Epic")};
		const int32 Preset = Current->GetQualityPreset();
		if (Preset != INDEX_NONE)
		{
			Row.SetupRow(Index, Label, Options, Preset, bEnabled);
			break;
		}

		// Mixed groups: "Custom", and a step goes from the lowest group's level.
		Row.SetupRow(Index, Label, Options, Current->ScalabilityQuality.GetMinQualityLevel(), bEnabled);
		Row.ShowValueOverride(LOCTEXT("QualityCustom", "Custom"));
		break;
	}
	case EVestigeSettingRowId::WindowMode:
	{
		const TArray<FText> Options = {
			LOCTEXT("Fullscreen", "Fullscreen"), LOCTEXT("Borderless", "Borderless"), LOCTEXT("Windowed", "Windowed")};
		Row.SetupRow(Index, Label, Options, Algo::IndexOf(VestigeSettingRows::WindowModes, PendingWindowMode), bEnabled);
		break;
	}
	case EVestigeSettingRowId::Resolution:
		RefreshResolutionRow();
		break;
	case EVestigeSettingRowId::VSync:
		Row.SetupRow(Index, Label, VestigeSettingRows::MakeSwitchOptions(), VestigeSettingRows::GetSwitchOption(Current->IsVSyncEnabled()),
			bEnabled);
		break;
	case EVestigeSettingRowId::ReducedMotion:
		Row.SetupRow(Index, Label, VestigeSettingRows::MakeSwitchOptions(), VestigeSettingRows::GetSwitchOption(Current->IsMotionReduced()),
			bEnabled);
		break;
	default:
		break;
	}
}

void UVestigeSettingsWidget::RefreshResolutionRow()
{
	const UVestigeSettingsLocal* Current = ActiveSettings.Get();
	const int32 Index = static_cast<int32>(EVestigeSettingRowId::Resolution);
	if (!Current || !Rows.IsValidIndex(Index))
	{
		return;
	}

	// Judged on the pending mode. Borderless draws at the desktop's size, so that row shows it and doesn't change.
	const bool bBorderless = PendingWindowMode == EWindowMode::WindowedFullscreen;
	const FIntPoint Shown = bBorderless ? Current->GetDesktopResolution() : PendingResolution;
	ShownResolutions = Current->GetResolutionsFor(PendingWindowMode);
	int32 Selected = ShownResolutions.IndexOfByKey(Shown);
	if (Selected == INDEX_NONE)
	{
		Selected = ShownResolutions.Add(Shown);
	}

	TArray<FText> Options;
	for (const FIntPoint& Resolution : ShownResolutions)
	{
		Options.Add(VestigeSettingRows::MakeResolutionText(Resolution));
	}

	// SetIsEnabled(false), never SetIsInteractionEnabled(false): a disabled row isn't focusable, so navigation skips it.
	Rows[Index]->SetupRow(Index, VestigeSettingRows::GetLabel(EVestigeSettingRowId::Resolution), MoveTemp(Options), Selected, !bBorderless);
}

void UVestigeSettingsWidget::HandleRowChanged(UVestigeSettingRow& Row, int32 Selected)
{
	UVestigeSettingsLocal* Current = ActiveSettings.Get();
	if (!Current)
	{
		return;
	}

	const EVestigeSettingRowId Id = static_cast<EVestigeSettingRowId>(Row.GetRowIndex());
	if (VestigeSettingRows::IsVolume(Id))
	{
		Current->SetVolumePercent(VestigeSettingRows::GetCategory(Id), Selected * VestigeSettingRows::VolumeStepPercent);
		return;
	}

	switch (Id)
	{
	case EVestigeSettingRowId::Quality:
		Current->SetQualityPreset(Selected);
		break;
	case EVestigeSettingRowId::WindowMode:
	case EVestigeSettingRowId::Resolution:
		SetPendingFromRow(Id, Selected);
		break;
	case EVestigeSettingRowId::VSync:
		Current->SetVSyncAndApply(Selected == VestigeSettingRows::OnOption);
		break;
	case EVestigeSettingRowId::ReducedMotion:
		Current->SetMotionReduced(Selected == VestigeSettingRows::OnOption);
		break;
	default:
		break;
	}
}

void UVestigeSettingsWidget::SetPendingFromRow(EVestigeSettingRowId Id, int32 Selected)
{
	const UVestigeSettingsLocal* Current = ActiveSettings.Get();
	if (!Current)
	{
		return;
	}

	// Nothing applies here: only Apply does.
	if (Id == EVestigeSettingRowId::WindowMode)
	{
		PendingWindowMode = VestigeSettingRows::WindowModes[FMath::Clamp(Selected, 0, UE_ARRAY_COUNT(VestigeSettingRows::WindowModes) - 1)];
		PendingResolution = Current->ChooseResolution(PendingWindowMode, PendingResolution);
		RefreshResolutionRow();
	}
	else if (ShownResolutions.IsValidIndex(Selected))
	{
		PendingResolution = ShownResolutions[Selected];
	}
	RefreshButtons();
	RefreshHint();
}

void UVestigeSettingsWidget::ReadPendingDisplay()
{
	if (const UVestigeSettingsLocal* Current = ActiveSettings.Get())
	{
		PendingWindowMode = Current->GetFullscreenMode();
		PendingResolution = Current->GetScreenResolution();
	}
}

bool UVestigeSettingsWidget::HasPendingDisplay() const
{
	const UVestigeSettingsLocal* Current = ActiveSettings.Get();
	if (!Current)
	{
		return false;
	}
	if (PendingWindowMode != Current->GetFullscreenMode())
	{
		return true;
	}

	// Borderless draws at the desktop's size, so its resolution is never a change.
	return PendingWindowMode != EWindowMode::WindowedFullscreen && PendingResolution != Current->GetScreenResolution();
}

void UVestigeSettingsWidget::RefreshButtons()
{
	// SetIsEnabled(false), so navigation skips Apply while there is nothing to apply. The confirm takes the buttons' place while it is up.
	const bool bCanApply = !bConfirming && HasPendingDisplay();
	const ESlateVisibility ButtonVisibility = bConfirming ? ESlateVisibility::Collapsed : ESlateVisibility::Visible;
	ApplyButton->SetIsEnabled(bCanApply);
	ApplyButton->SetVisibility(ButtonVisibility);
	if (BackButton)
	{
		BackButton->SetVisibility(ButtonVisibility);
	}
	LinkButtons(bCanApply);
}

void UVestigeSettingsWidget::LinkButtons(bool bCanApply)
{
	// While Apply is disabled it can't take the focus, so no link points at it.
	if (ResetUIScaleButton)
	{
		if (UWidget* Below = bCanApply ? ApplyButton : BackButton)
		{
			ResetUIScaleButton->SetNavigationRuleExplicit(EUINavigation::Down, Below);
		}
		else
		{
			ResetUIScaleButton->SetNavigationRuleBase(EUINavigation::Down, EUINavigationRule::Escape);
		}
	}
	if (!BackButton)
	{
		return;
	}
	if (bCanApply)
	{
		ApplyButton->SetNavigationRuleExplicit(EUINavigation::Right, BackButton);
		BackButton->SetNavigationRuleExplicit(EUINavigation::Left, ApplyButton);
	}
	else
	{
		BackButton->SetNavigationRuleBase(EUINavigation::Left, EUINavigationRule::Escape);
	}
}

void UVestigeSettingsWidget::PressApply()
{
	UVestigeSettingsLocal* Current = ActiveSettings.Get();
	if (!Current || bConfirming || !HasPendingDisplay())
	{
		return;
	}

	Current->ApplyDisplay(PendingWindowMode, PendingResolution);
	StartConfirm();
}

void UVestigeSettingsWidget::PressKeep()
{
	if (!bConfirming)
	{
		return;
	}
	if (UVestigeSettingsLocal* Current = ActiveSettings.Get())
	{
		Current->KeepDisplay();
	}
	EndConfirm();
}

void UVestigeSettingsWidget::PressRevert()
{
	if (!bConfirming)
	{
		return;
	}
	if (UVestigeSettingsLocal* Current = ActiveSettings.Get())
	{
		Current->RevertDisplay();
	}
	EndConfirm();
}

void UVestigeSettingsWidget::StartConfirm()
{
	bConfirming = true;
	bFocusWindowMode = false;
	SecondsLeft = VestigeSettings::DisplayConfirmSeconds;
	UpdateConfirmText();

	// In this order, so the focus is never left on a disabled widget: show the panel, ask for the focus, then disable the rest.
	ConfirmPanel->SetVisibility(ESlateVisibility::Visible);
	RequestRefreshFocus();
	RowList->SetIsEnabled(false);
	if (UIScaleSlider && ResetUIScaleButton)
	{
		UIScaleSlider->SetIsEnabled(false);
		ResetUIScaleButton->SetIsEnabled(false);
	}
	RefreshButtons();

	// Real time: a world timer stops while the game is paused, and would leave the confirm up for good.
	constexpr float OneSecond = 1.f;
	ConfirmTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,
															 [this](float)
															 {
																 CountDownConfirm();
																 return bConfirming;
															 }),
		OneSecond);
	RefreshHint();
}

void UVestigeSettingsWidget::EndConfirm()
{
	bConfirming = false;
	FTSTicker::RemoveTicker(ConfirmTicker);
	ConfirmTicker.Reset();

	// In this order: the rows show the applied values again, the focus moves to the Window mode row, then the panel goes.
	RowList->SetIsEnabled(true);
	if (UIScaleSlider && ResetUIScaleButton)
	{
		UIScaleSlider->SetIsEnabled(true);
		ResetUIScaleButton->SetIsEnabled(true);
	}
	ReadPendingDisplay();
	RefreshRows();
	bFocusWindowMode = true;
	RequestRefreshFocus();
	ConfirmPanel->SetVisibility(ESlateVisibility::Collapsed);
}

void UVestigeSettingsWidget::UpdateConfirmText()
{
	ConfirmText->SetText(FText::FormatNamed(
		LOCTEXT("ConfirmText", "Keep these display settings? Reverting in {Seconds} s"), TEXT("Seconds"), FText::AsNumber(SecondsLeft)));
}

void UVestigeSettingsWidget::CountDownConfirm()
{
	if (!bConfirming)
	{
		return;
	}

	--SecondsLeft;
	if (SecondsLeft <= 0)
	{
		PressRevert();
		return;
	}
	UpdateConfirmText();
}

FText UVestigeSettingsWidget::FormatHint(EVestigeHintDevice Device, EVestigeSettingsHint State, const FVestigeSettingsHintKeys& Keys)
{
	const bool bPad = Device == EVestigeHintDevice::Gamepad;
	const FText& Leave = bPad ? Keys.Back : Keys.Close;
	switch (State)
	{
	case EVestigeSettingsHint::Pending:
		return bPad ? FText::FormatNamed(LOCTEXT("PadPendingHint", "D-pad Change   {Apply} Apply   {Back} Close"), TEXT("Apply"),
						  Keys.Apply, TEXT("Back"), Leave)
					: FText::FormatNamed(LOCTEXT("KeyPendingHint", "Arrows Change   {Apply} Apply   {Close} Close"), TEXT("Apply"),
						  Keys.Apply, TEXT("Close"), Leave);
	case EVestigeSettingsHint::Confirming:
		return bPad ? FText::FormatNamed(
						  LOCTEXT("PadConfirmHint", "{Accept} Keep   {Back} Revert"), TEXT("Accept"), Keys.Accept, TEXT("Back"), Leave)
					: FText::FormatNamed(
						  LOCTEXT("KeyConfirmHint", "{Accept} Keep   {Close} Revert"), TEXT("Accept"), Keys.Accept, TEXT("Close"), Leave);
	case EVestigeSettingsHint::Browsing:
		break;
	}
	return bPad ? FText::FormatNamed(LOCTEXT("PadHint", "D-pad Change   {Back} Close"), TEXT("Back"), Leave)
				: FText::FormatNamed(LOCTEXT("KeyHint", "Arrows Change   {Close} Close"), TEXT("Close"), Leave);
}

void UVestigeSettingsWidget::RefreshHint()
{
	FVestigeSettingsHintKeys Keys;
	if (const UInputMappingContext* Mapping = InputMapping)
	{
		const auto FindKeyName = [this, Mapping](const UInputAction* Action)
		{
			if (!Action)
			{
				return FText::GetEmpty();
			}
			const FKey Key = VestigeKeyHints::FindHintKey(*Mapping, *Action, HintDevice);
			return Key.IsValid() ? VestigeKeyHints::GetKeyName(Key) : FText::GetEmpty();
		};
		Keys.Close = FindKeyName(CloseAction);
		Keys.Back = FindKeyName(BackAction);
		Keys.Apply = FindKeyName(ApplyAction);
	}

	// No mapping names the accept keys: they are Slate's own.
	Keys.Accept = VestigeKeyHints::GetKeyName(HintDevice == EVestigeHintDevice::Gamepad ? EKeys::Gamepad_FaceButton_Bottom : EKeys::Enter);

	EVestigeSettingsHint State = EVestigeSettingsHint::Browsing;
	if (bConfirming)
	{
		State = EVestigeSettingsHint::Confirming;
	}
	else if (HasPendingDisplay())
	{
		State = EVestigeSettingsHint::Pending;
	}
	HintText->SetText(FormatHint(HintDevice, State, Keys));
}

void UVestigeSettingsWidget::UpdateHintDevice(ECommonInputType InputType)
{
	const EVestigeHintDevice NewDevice = VestigeKeyHints::GetHintDevice(InputType);
	if (NewDevice == HintDevice)
	{
		return;
	}
	HintDevice = NewDevice;
	RefreshHint();
}

void UVestigeSettingsWidget::PressClose()
{
	// During the confirm, close and back mean revert, and the screen stays open.
	if (bConfirming)
	{
		PressRevert();
		return;
	}
	DeactivateWidget();
}

#if WITH_DEV_AUTOMATION_TESTS
void UVestigeSettingsWidget::UseSettingsForTests(UVestigeSettingsLocal* InSettings)
{
	SettingsForTests = InSettings;

	// On an open screen the rows and the pending values follow the new settings.
	if (ActiveSettings.IsValid())
	{
		ActiveSettings = InSettings;
		ReadPendingDisplay();
		RefreshRows();
	}
}

UVestigeSettingRow* UVestigeSettingsWidget::GetRowForTests(EVestigeSettingRowId Id) const
{
	const int32 Index = static_cast<int32>(Id);
	return Rows.IsValidIndex(Index) ? Rows[Index].Get() : nullptr;
}

void UVestigeSettingsWidget::SetDeviceForTests(EVestigeHintDevice Device)
{
	HintDevice = Device;
	RefreshHint();
}

UWidget* UVestigeSettingsWidget::GetRowListForTests() const
{
	return RowList;
}

FText UVestigeSettingsWidget::GetHintTextForTests() const
{
	return HintText->GetText();
}
#endif

#undef LOCTEXT_NAMESPACE
