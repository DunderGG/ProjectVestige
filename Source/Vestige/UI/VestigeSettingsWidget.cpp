// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeSettingsWidget.h"

#include "Algo/IndexOf.h"
#include "CommonInputSubsystem.h"
#include "CommonInputTypeEnum.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/VestigeSettingsLocal.h"
#include "Core/VestigeSettingsLog.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Input/CommonUIInputTypes.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeSettingRow.h"

#define LOCTEXT_NAMESPACE "VestigeSettingsWidget"

namespace VestigeSettingRows
{
	/** Volumes step in tenths. */
	constexpr int32 VolumeStepPercent = 10;
	constexpr int32 VolumeOptionCount = VestigeVolume::MaxPercent / VolumeStepPercent + 1;

	/** The window modes in the order of their row's options. */
	constexpr EWindowMode::Type WindowModes[] = {EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed};

	constexpr int32 VSyncOnOption = 1;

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
		case EVestigeSettingRowId::Count:
			break;
		}
		return FText::GetEmpty();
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
	if (!CloseAction || !BackAction)
	{
		VESTIGE_LOG(this, LogVestigeSettings, Error, "Close Action or Back Action isn't set on {Class}, so the settings have no keys.",
			GetClass()->GetName());
		return;
	}

	// Not shown in an action bar: the screen has its own hint line. Not a back handler either, as the bag isn't.
	constexpr bool bShowInActionBar = false;
	RegisterUIActionBinding(
		FBindUIActionArgs(CloseAction.Get(), bShowInActionBar, FSimpleDelegate::CreateUObject(this, &UVestigeSettingsWidget::PressClose)));
	RegisterUIActionBinding(
		FBindUIActionArgs(BackAction.Get(), bShowInActionBar, FSimpleDelegate::CreateUObject(this, &UVestigeSettingsWidget::PressClose)));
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

	BuildRows();
	RefreshRows();
	HoldClock();

	// Last: Common UI asks for the desired focus target while Super broadcasts OnActivated(), and the rows exist by now.
	Super::NativeOnActivated();
}

void UVestigeSettingsWidget::NativeOnDeactivated()
{
	if (UVestigeSettingsLocal* Followed = ActiveSettings.Get())
	{
		Followed->SaveSettings();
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
	ReleaseClock();
	Super::NativeOnDeactivated();
}

void UVestigeSettingsWidget::HoldClock()
{
	if (UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(GetWorld()))
	{
		Clock->Hold(VestigeSettings::ClockHold);
		HeldClock = Clock;
	}
}

void UVestigeSettingsWidget::ReleaseClock()
{
	// Only the clock it held, so no release of a reason it never held.
	if (UVestigeClockSubsystem* Clock = HeldClock.Get())
	{
		Clock->Release(VestigeSettings::ClockHold);
	}
	HeldClock.Reset();
}

UWidget* UVestigeSettingsWidget::NativeGetDesiredFocusTarget() const
{
	return Rows.IsEmpty() ? nullptr : Rows[0].Get();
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
}

void UVestigeSettingsWidget::RefreshRows()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeSettingsWidget::RefreshRows);

	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		RefreshRow(static_cast<EVestigeSettingRowId>(Index));
	}
	RefreshHint();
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
		Row.SetupRow(Index, Label, Options, Algo::IndexOf(VestigeSettingRows::WindowModes, Current->GetFullscreenMode()), bEnabled);
		break;
	}
	case EVestigeSettingRowId::Resolution:
		RefreshResolutionRow();
		break;
	case EVestigeSettingRowId::VSync:
		Row.SetupRow(Index, Label, {LOCTEXT("VSyncOff", "Off"), LOCTEXT("VSyncOn", "On")},
			Current->IsVSyncEnabled() ? VestigeSettingRows::VSyncOnOption : 0, bEnabled);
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

	const EWindowMode::Type Mode = Current->GetFullscreenMode();
	const bool bBorderless = Mode == EWindowMode::WindowedFullscreen;

	// Borderless draws at the desktop's size, so that row shows it and doesn't change.
	const FIntPoint Shown = bBorderless ? Current->GetDesktopResolution() : Current->GetScreenResolution();
	ShownResolutions = Current->GetResolutionsFor(Mode);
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
		Current->SetWindowModeAndApply(
			VestigeSettingRows::WindowModes[FMath::Clamp(Selected, 0, UE_ARRAY_COUNT(VestigeSettingRows::WindowModes) - 1)]);
		RefreshResolutionRow();
		break;
	case EVestigeSettingRowId::Resolution:
		if (ShownResolutions.IsValidIndex(Selected))
		{
			Current->SetResolutionAndApply(ShownResolutions[Selected]);
		}
		break;
	case EVestigeSettingRowId::VSync:
		Current->SetVSyncAndApply(Selected == VestigeSettingRows::VSyncOnOption);
		break;
	default:
		break;
	}
}

FText UVestigeSettingsWidget::FormatHint(EVestigeHintDevice Device, const FText& CloseKey, const FText& BackKey)
{
	if (Device == EVestigeHintDevice::Gamepad)
	{
		return FText::FormatNamed(LOCTEXT("PadHint", "D-pad Change   {Back} Close"), TEXT("Back"), BackKey);
	}
	return FText::FormatNamed(LOCTEXT("KeyHint", "Arrows Change   {Close} Close"), TEXT("Close"), CloseKey);
}

void UVestigeSettingsWidget::RefreshHint()
{
	FText CloseKey;
	FText BackKey;
	if (const UInputMappingContext* Mapping = InputMapping)
	{
		if (CloseAction)
		{
			const FKey Key = VestigeKeyHints::FindHintKey(*Mapping, *CloseAction, HintDevice);
			CloseKey = Key.IsValid() ? VestigeKeyHints::GetKeyName(Key) : FText::GetEmpty();
		}
		if (BackAction)
		{
			const FKey Key = VestigeKeyHints::FindHintKey(*Mapping, *BackAction, HintDevice);
			BackKey = Key.IsValid() ? VestigeKeyHints::GetKeyName(Key) : FText::GetEmpty();
		}
	}
	HintText->SetText(FormatHint(HintDevice, CloseKey, BackKey));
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
	DeactivateWidget();
}

#if WITH_DEV_AUTOMATION_TESTS
void UVestigeSettingsWidget::UseSettingsForTests(UVestigeSettingsLocal* InSettings)
{
	SettingsForTests = InSettings;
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

FText UVestigeSettingsWidget::GetHintTextForTests() const
{
	return HintText->GetText();
}
#endif

#undef LOCTEXT_NAMESPACE
