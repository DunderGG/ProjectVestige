// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AnalogSlider.h"
#include "AbilitySystem/VestigeGameplayTags.h"
#include "CommonActivatableWidget.h"
#include "Components/Border.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/UserInterfaceSettings.h"
#include "EnhancedInputSubsystems.h"
#include "Farming/FarmingComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "Game/VestigePlayerController.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Player/VestigeInputConfig.h"
#include "Player/VestigePlayerCharacter.h"
#include "Tests/VestigeTestGame.h"
#include "Tests/VestigeTestSettingsLocal.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeBagWidget.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigePauseMenuWidget.h"
#include "UI/VestigeSettingButton.h"
#include "UI/VestigeSettingRow.h"
#include "UI/VestigeSettingsWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeSettingsInputTests
{
	/** Restore the process-wide DPI multiplier after the scaled input test. */
	class FScopedLargeScale
	{
	public:
		FScopedLargeScale() : Original(GetDefault<UUserInterfaceSettings>()->ApplicationScale)
		{
			GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = 1.5f;
		}
		void ForceScroll(USizeBox* InFrame)
		{
			Frame = InFrame;
			OriginalHeight = InFrame->GetHeightOverride();
			InFrame->SetHeightOverride(180.f);
		}
		~FScopedLargeScale()
		{
			GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = Original;
			if (USizeBox* Current = Frame.Get())
			{
				Current->SetHeightOverride(OriginalHeight);
			}
		}

	private:
		float Original;
		float OriginalHeight = 0.f;
		TWeakObjectPtr<USizeBox> Frame;
	};
	/** How long the game gets to show the HUD, map the menu key and open the screen. */
	const FTimespan SetupTimeout = FTimespan::FromSeconds(15.0);

	/** How long a key gets to do its work. A bug shows as this running out, so it is short. */
	const FTimespan KeyTimeout = FTimespan::FromSeconds(3.0);

	/** Frames to let pass after a screen closes or a key is sent, so Common UI has switched its input mode back. */
	constexpr int32 SettleFrames = 10;

	const TCHAR* const MenuContextPath = TEXT("/Game/Vestige/Input/IMC_Menu.IMC_Menu");

	using VestigeTestGame::FindGameWorld;

	AVestigePlayerController* FindController()
	{
		const UWorld* World = FindGameWorld();
		return World ? Cast<AVestigePlayerController>(World->GetFirstPlayerController()) : nullptr;
	}

	AVestigePlayerCharacter* FindFarmer()
	{
		const APlayerController* Controller = FindController();
		return Controller ? Cast<AVestigePlayerCharacter>(Controller->GetPawn()) : nullptr;
	}

	/** The settings screen the HUD made in the game, or none before the first request. */
	UVestigeSettingsWidget* FindSettings()
	{
		const UWorld* World = FindGameWorld();
		for (TObjectIterator<UVestigeSettingsWidget> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World)
			{
				return *It;
			}
		}
		return nullptr;
	}

	UVestigeBagWidget* FindBag()
	{
		const UWorld* World = FindGameWorld();
		for (TObjectIterator<UVestigeBagWidget> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World)
			{
				return *It;
			}
		}
		return nullptr;
	}

	bool IsSettingsOpen()
	{
		const UVestigeSettingsWidget* Settings = FindSettings();
		return Settings && Settings->IsActivated();
	}

	bool IsBagOpen()
	{
		const UVestigeBagWidget* Bag = FindBag();
		return Bag && Bag->IsActivated();
	}

	UEnhancedInputLocalPlayerSubsystem* FindInputSubsystem()
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		return LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	}

	/** Whether the context a screen's Common UI InputMapping names is applied for the player. */
	bool HasScreenKeys(const UCommonActivatableWidget* Screen)
	{
		const UEnhancedInputLocalPlayerSubsystem* Input = FindInputSubsystem();
		const FObjectProperty* Property = FindFProperty<FObjectProperty>(UCommonActivatableWidget::StaticClass(), TEXT("InputMapping"));
		const UInputMappingContext* Mapping =
			Property && Screen ? Cast<UInputMappingContext>(Property->GetObjectPropertyValue_InContainer(Screen)) : nullptr;
		return Input && Mapping && Input->HasMappingContext(Mapping);
	}

	/** The pause menu, closed by a method's start: a key in the settings' tests must not be left to it. */
	UVestigePauseMenuWidget* FindPauseMenu()
	{
		const UWorld* World = FindGameWorld();
		for (TObjectIterator<UVestigePauseMenuWidget> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World)
			{
				return *It;
			}
		}
		return nullptr;
	}

	bool HasMenuKey()
	{
		const UEnhancedInputLocalPlayerSubsystem* Input = FindInputSubsystem();
		const UInputMappingContext* Menu = LoadObject<UInputMappingContext>(nullptr, MenuContextPath);
		return Input && Menu && Input->HasMappingContext(Menu);
	}

	/** The row of the settings screen user 0's Slate focus is on, or Count. */
	EVestigeSettingRowId FindFocusedRow()
	{
		const UVestigeSettingsWidget* Settings = FindSettings();
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (!Settings || !LocalPlayer || !FSlateApplication::IsInitialized())
		{
			return EVestigeSettingRowId::Count;
		}
		const int32 UserIndex = LocalPlayer->GetControllerId();
		for (int32 Index = 0; Index < static_cast<int32>(EVestigeSettingRowId::Count); ++Index)
		{
			const UVestigeSettingRow* Row = Settings->GetRowForTests(static_cast<EVestigeSettingRowId>(Index));
			const TSharedPtr<SWidget> Widget = Row ? Row->GetCachedWidget() : nullptr;
			if (Widget
				&& (FSlateApplication::Get().GetUserFocusedWidget(UserIndex) == Widget
					|| FSlateApplication::Get().HasUserFocusedDescendants(Widget.ToSharedRef(), UserIndex)))
			{
				return static_cast<EVestigeSettingRowId>(Index);
			}
		}
		return EVestigeSettingRowId::Count;
	}

	/** The settings screen's Back button, or none. */
	UWidget* FindBackButton()
	{
		const UVestigeSettingsWidget* Settings = FindSettings();
		return Settings ? Settings->GetWidgetFromName(TEXT("BackButton")) : nullptr;
	}

	/** Sets user 0's Slate focus on a row. */
	bool FocusRow(EVestigeSettingRowId Id)
	{
		const UVestigeSettingsWidget* Settings = FindSettings();
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		const UVestigeSettingRow* Row = Settings ? Settings->GetRowForTests(Id) : nullptr;
		const TSharedPtr<SWidget> Widget = Row ? Row->GetCachedWidget() : nullptr;
		return Widget && LocalPlayer && FSlateApplication::IsInitialized()
			&& FSlateApplication::Get().SetUserFocus(LocalPlayer->GetControllerId(), Widget);
	}

	/** Whether user 0's Slate focus is on Widget or inside it. */
	bool IsFocused(const UWidget* Widget)
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		const TSharedPtr<SWidget> Cached = Widget ? Widget->GetCachedWidget() : nullptr;
		if (!Cached || !LocalPlayer || !FSlateApplication::IsInitialized())
		{
			return false;
		}
		const int32 UserIndex = LocalPlayer->GetControllerId();
		return FSlateApplication::Get().GetUserFocusedWidget(UserIndex) == Cached
			|| FSlateApplication::Get().HasUserFocusedDescendants(Cached.ToSharedRef(), UserIndex);
	}

	/** Test settings, rooted for the length of a method, that the open screen follows instead of the engine's: a display apply never resizes the game's window. */
	UVestigeTestSettingsLocal* MakeTestSettings()
	{
		UVestigeTestSettingsLocal* Test = NewObject<UVestigeTestSettingsLocal>();
		Test->AddToRoot();
		Test->SetToDefaults();
		Test->SetFullscreenMode(EWindowMode::WindowedFullscreen);
		Test->SetVSyncEnabled(true);
		return Test;
	}

	/** Presses Key through all of Slate, as the keyboard or the pad does, so it reaches the game viewport and Common UI's router. */
	void SendKeyDown(const FKey& Key)
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (LocalPlayer && FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(Key, FModifierKeysState(), LocalPlayer->GetControllerId(), false, 0, 0));
		}
	}

	void SendKeyUp(const FKey& Key)
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (LocalPlayer && FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(Key, FModifierKeysState(), LocalPlayer->GetControllerId(), false, 0, 0));
		}
	}

	void SendKey(const FKey& Key)
	{
		SendKeyDown(Key);
		SendKeyUp(Key);
	}

	/** Focuses a widget using the local player's Slate user. */
	bool FocusWidget(const UWidget* Widget)
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		const TSharedPtr<SWidget> Cached = Widget ? Widget->GetCachedWidget() : nullptr;
		return LocalPlayer && Cached && FSlateApplication::IsInitialized()
			&& FSlateApplication::Get().SetUserFocus(LocalPlayer->GetControllerId(), Cached);
	}

	/**
	 * Whether the pad's cursor is on the widget. On the pad, Common UI turns the accept button into a click at the cursor, which
	 * follows the focus and the layout a frame later, so a test waits for it before pressing.
	 */
	bool IsPadCursorOn(const UWidget* Widget)
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (!Widget || !LocalPlayer || !FSlateApplication::IsInitialized())
		{
			return false;
		}
		const TSharedPtr<FSlateUser> SlateUser = FSlateApplication::Get().GetUser(LocalPlayer->GetControllerId());
		return SlateUser && Widget->GetCachedGeometry().IsUnderLocation(SlateUser->GetCursorPosition());
	}

	/** Sends a real Slate mouse click at a fraction of a widget's width. */
	void ClickWidget(const UWidget* Widget, float Fraction)
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (!Widget || !LocalPlayer || !FSlateApplication::IsInitialized())
		{
			return;
		}
		const FGeometry& Geometry = Widget->GetCachedGeometry();
		const FVector2D Size = Geometry.GetLocalSize();
		const FVector2D Position = Geometry.LocalToAbsolute(FVector2D(Size.X * Fraction, Size.Y * 0.5));
		const uint32 UserIndex = LocalPlayer->GetControllerId();
		const FPointerEvent Move(UserIndex, 0, Position, Position, TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
		FSlateApplication::Get().ProcessMouseMoveEvent(Move, true);
		const FPointerEvent Down(
			UserIndex, 0, Position, Position, TSet<FKey>{EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		const FPointerEvent Up(UserIndex, 0, Position, Position, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		FSlateApplication::Get().ProcessMouseButtonDownEvent(TSharedPtr<FGenericWindow>(), Down);
		FSlateApplication::Get().ProcessMouseButtonUpEvent(Up);
	}

	/** The colour of the border named Name in Parent, or none when Parent has no such border. */
	TOptional<FLinearColor> FindBorderColor(const UUserWidget* Parent, const TCHAR* Name)
	{
		const UBorder* Border = Parent ? Cast<UBorder>(Parent->GetWidgetFromName(Name)) : nullptr;
		return Border ? Border->GetBrushColor() : TOptional<FLinearColor>();
	}

	/** The colour behind a row. */
	TOptional<FLinearColor> FindRowColor(EVestigeSettingRowId Id)
	{
		const UVestigeSettingsWidget* Settings = FindSettings();
		return FindBorderColor(Settings ? Settings->GetRowForTests(Id) : nullptr, TEXT("Highlight"));
	}

	/** The colour behind the UI scale's label and slider. */
	TOptional<FLinearColor> FindScaleColor()
	{
		return FindBorderColor(FindSettings(), TEXT("UIScaleHighlight"));
	}

	/** Keys sent to the settings in the running game. Runs only in an off-screen game (Tools/Verify-Vestige.ps1 -Game). */
	TEST_CLASS_WITH_FLAGS(SettingsInput, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		int32 FramesWaited = 0;
		UVestigeTestSettingsLocal* TestSettings = nullptr;
		TSharedPtr<FScopedLargeScale> LargeScale;

		/** How a row looks with the focus and without it, noted by ExpectTheRowAboveTheScaleLit. */
		TOptional<FLinearColor> LitRowColor;
		TOptional<FLinearColor> UnlitRowColor;

		/** The slider's handle in WBP_Settings, noted by OpenAboveTheScale before the slider first has the focus. */
		FLinearColor UnlitHandleColor;

		/** Opens the screen, swaps in test settings, steps the window mode to Windowed with the D-pad and waits for Apply to be enabled. */
		void OpenWithAPendingDisplay()
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			TestCommandBuilder
				.Then(
					[this]()
					{
						TestSettings = MakeTestSettings();
						FindSettings()->UseSettingsForTests(TestSettings);
						FocusRow(EVestigeSettingRowId::WindowMode);
					})
				.Until(
					TEXT("the window mode row has the focus"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::WindowMode;
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Right);
					})
				.Until(
					TEXT("the window mode is pending"),
					[]()
					{
						return FindSettings()->HasPendingDisplay();
					},
					KeyTimeout);
		}

		/** Waits until the confirm is up and the focus is on Keep. */
		void WaitForTheConfirm()
		{
			TestCommandBuilder
				.Until(
					TEXT("the confirm is up"),
					[]()
					{
						return FindSettings()->IsConfirmingDisplay();
					},
					KeyTimeout)
				.Until(
					TEXT("the focus is on Keep"),
					[]()
					{
						return IsFocused(FindSettings()->GetKeepButtonForTests());
					},
					KeyTimeout);
		}

		/** Sends Key while a change is pending and expects the test settings to have applied it once and the confirm to be up. */
		void ExpectKeyToApply(const FKey& Key)
		{
			OpenWithAPendingDisplay();
			TestCommandBuilder.Then(
				[Key]()
				{
					SendKey(Key);
				});
			WaitForTheConfirm();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(TestSettings->DisplayApplyCount == 1));
					ASSERT_THAT(IsTrue(TestSettings->GetFullscreenMode() == EWindowMode::Windowed));
				});
		}

		/** Starts a confirm, sends Key and expects it to revert with the screen still open. */
		void ExpectKeyToRevert(const FKey& Key)
		{
			ExpectKeyToApply(EKeys::F);
			TestCommandBuilder
				.Then(
					[Key]()
					{
						SendKey(Key);
					})
				.Until(
					TEXT("the confirm ended"),
					[]()
					{
						return !FindSettings()->IsConfirmingDisplay();
					},
					KeyTimeout);
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsSettingsOpen()));
					ASSERT_THAT(IsTrue(TestSettings->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
				});
		}

		/** Waits for the farmer and the menu key, then closes a screen an earlier method left open, and lets Common UI settle. */
		void StartFromAClosedGame()
		{
			TestCommandBuilder
				.Until(
					TEXT("the farmer is in the game"),
					[]()
					{
						return FindFarmer() != nullptr;
					},
					SetupTimeout)
				.Until(
					TEXT("the menu key is mapped"),
					[]()
					{
						return HasMenuKey();
					},
					SetupTimeout)
				.Then(
					[]()
					{
						if (UVestigeSettingsWidget* Open = FindSettings(); Open && Open->IsActivated())
						{
							Open->DeactivateWidget();
						}
						if (UVestigePauseMenuWidget* Open = FindPauseMenu(); Open && Open->IsActivated())
						{
							Open->DeactivateWidget();
						}
						if (UVestigeBagWidget* Open = FindBag(); Open && Open->IsActivated())
						{
							Open->DeactivateWidget();
						}
					})
				.Until(
					TEXT("the screens are closed"),
					[]()
					{
						const UVestigePauseMenuWidget* Menu = FindPauseMenu();
						return !IsSettingsOpen() && !IsBagOpen() && !(Menu && Menu->IsActivated());
					},
					SetupTimeout)
				.Then(
					[this]()
					{
						// A method that swapped in test settings left them on the closed screen: the engine's settings are the default again.
						if (UVestigeSettingsWidget* Closed = FindSettings())
						{
							Closed->UseSettingsForTests(nullptr);
						}
						if (TestSettings)
						{
							TestSettings->RemoveFromRoot();
							TestSettings = nullptr;
						}
					});
			WaitFrames();
		}

		/** A few frames, for a key's effect to land or the input mode to switch back. */
		void WaitFrames()
		{
			TestCommandBuilder
				.Then(
					[this]()
					{
						FramesWaited = 0;
					})
				.Until(
					TEXT("a few frames have passed"),
					[this]()
					{
						return ++FramesWaited > SettleFrames;
					},
					SetupTimeout);
		}

		/** Waits until the settings are open, their keys are mapped and the focus is on a row. */
		void WaitForTheOpenScreen()
		{
			TestCommandBuilder
				.Until(
					TEXT("the settings are open"),
					[]()
					{
						return IsSettingsOpen();
					},
					KeyTimeout)
				.Until(
					TEXT("the screen's keys are mapped"),
					[]()
					{
						return HasScreenKeys(FindSettings());
					},
					SetupTimeout)
				.Until(
					TEXT("Common UI put the focus on a row"),
					[]()
					{
						return FindFocusedRow() != EVestigeSettingRowId::Count;
					},
					SetupTimeout);
		}

		/** Opens the screen as the pause menu's Settings does, without the menu. */
		void OpenWithTheRequest()
		{
			TestCommandBuilder.Then(
				[]()
				{
					FindController()->GetHUD<AVestigeHUD>()->ShowSettings();
				});
			WaitForTheOpenScreen();
			// The first gamepad key after a keyboard or mouse one switches Common UI's input type, and it asks for the desired focus target
			// again (the first row) before the key does its work. A harmless pad key makes the switch first.
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::Gamepad_RightShoulder);
				});
			WaitFrames();
		}

		/** Opens the settings and expects Key to close them. */
		void ExpectKeyToCloseTheSettings(const FKey& Key)
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			TestCommandBuilder
				.Then(
					[Key]()
					{
						SendKey(Key);
					})
				.Until(
					TEXT("the key closed the settings"),
					[]()
					{
						return !IsSettingsOpen();
					},
					KeyTimeout);
		}

		TEST_METHOD(EscapeClosesTheSettings) { ExpectKeyToCloseTheSettings(EKeys::Escape); }

		TEST_METHOD(GamepadMenuClosesTheSettings) { ExpectKeyToCloseTheSettings(EKeys::Gamepad_Special_Right); }

		TEST_METHOD(GamepadBClosesTheSettings) { ExpectKeyToCloseTheSettings(EKeys::Gamepad_FaceButton_Right); }

		TEST_METHOD(TheDpadDownMovesToTheNextRow)
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			TestCommandBuilder
				.Then(
					[]()
					{
						FocusRow(EVestigeSettingRowId::MasterVolume);
						SendKey(EKeys::Gamepad_DPad_Down);
					})
				.Until(
					TEXT("the focus moved to the music volume"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::MusicVolume;
					},
					KeyTimeout);
		}

		TEST_METHOD(TheDpadDownSkipsTheDisabledResolutionRow)
		{
			StartFromAClosedGame();
			TestCommandBuilder.Then(
				[]()
				{
					// Borderless, so the resolution row is disabled. Set directly: no window change is wanted here.
					UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
					check(Settings);
					Settings->SetFullscreenMode(EWindowMode::WindowedFullscreen);
				});
			OpenWithTheRequest();
			TestCommandBuilder
				.Then(
					[]()
					{
						FocusRow(EVestigeSettingRowId::WindowMode);
						SendKey(EKeys::Gamepad_DPad_Down);
					})
				.Until(
					TEXT("the focus skipped the resolution and reached V-sync"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::VSync;
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Up);
					})
				.Until(
					TEXT("the focus went back over it to the window mode"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::WindowMode;
					},
					KeyTimeout);
		}

		TEST_METHOD(TheDpadLeftAndRightStepTheFocusedVolume)
		{
			StartFromAClosedGame();
			TestCommandBuilder.Then(
				[]()
				{
					UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
					check(Settings);
					Settings->SetVolumePercent(EVestigeVolumeCategory::Master, VestigeVolume::MaxPercent);
				});
			OpenWithTheRequest();
			TestCommandBuilder
				.Then(
					[]()
					{
						FocusRow(EVestigeSettingRowId::MasterVolume);
						SendKey(EKeys::Gamepad_DPad_Left);
					})
				.Until(
					TEXT("left lowered the master volume one step"),
					[]()
					{
						return UVestigeSettingsLocal::Get()->GetVolumePercent(EVestigeVolumeCategory::Master) == 90;
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Right);
					})
				.Until(
					TEXT("right raised it again"),
					[]()
					{
						return UVestigeSettingsLocal::Get()->GetVolumePercent(EVestigeVolumeCategory::Master) == 100;
					},
					KeyTimeout)
				.Then(
					[]()
					{
						// At the top the volume stops: no wrap to 0%.
						SendKey(EKeys::Gamepad_DPad_Right);
					});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(UVestigeSettingsLocal::Get()->GetVolumePercent(EVestigeVolumeCategory::Master) == 100));
					// The focus stayed on the row: a step is not a move.
					ASSERT_THAT(IsTrue(FindFocusedRow() == EVestigeSettingRowId::MasterVolume));
				});
		}

		TEST_METHOD(UIScaleRespondsToKeyboardAndScrollsToReset)
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			TestCommandBuilder.Then(
				[this]()
				{
					TestSettings = MakeTestSettings();
					FindSettings()->UseSettingsForTests(TestSettings);
					TestSettings->SetUIScalePercent(100);
					LargeScale = MakeShared<FScopedLargeScale>();
					// Force overflow to exercise Slate's focus scrolling even on a large game window.
					USizeBox* Frame = Cast<USizeBox>(FindSettings()->GetWidgetFromName(TEXT("SettingsScrollFrame")));
					ASSERT_THAT(IsNotNull(Frame));
					LargeScale->ForceScroll(Frame);
					SendKey(EKeys::LeftShift);
				});
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						FocusRow(EVestigeSettingRowId::VSync);
					})
				.Until(
					TEXT("V-sync has focus"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::VSync;
					},
					KeyTimeout);
			// Let the scroll box arrange the newly focused row before asking Slate to navigate from it.
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Down);
					})
				.Until(
					TEXT("keyboard navigation reaches Reduced motion"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::ReducedMotion;
					},
					KeyTimeout);
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Down);
					})
				.Until(
					TEXT("keyboard navigation reaches the scale slider"),
					[]()
					{
						return IsFocused(FindSettings()->GetUIScaleSliderForTests());
					},
					KeyTimeout);
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Right);
					})
				.Until(
					TEXT("the keyboard steps the scale"),
					[this]()
					{
						return TestSettings && TestSettings->GetUIScalePercent() == 110;
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Down);
					})
				.Until(
					TEXT("keyboard navigation reaches reset"),
					[]()
					{
						return IsFocused(FindSettings()->GetResetUIScaleButtonForTests());
					},
					KeyTimeout);
			WaitFrames();
			TestCommandBuilder
				.Then(
					[this]()
					{
						const UScrollBox* Scroll = Cast<UScrollBox>(FindSettings()->GetWidgetFromName(TEXT("SettingsScroll")));
						ASSERT_THAT(IsNotNull(Scroll));
						ASSERT_THAT(IsTrue(Scroll->GetScrollWhenFocusChanges() != EScrollWhenFocusChanges::NoScroll));
						ASSERT_THAT(IsTrue(Scroll->GetScrollOffset() > 0.f));
						SendKey(EKeys::Enter);
					})
				.Until(
					TEXT("keyboard reset restores 100 percent"),
					[this]()
					{
						return TestSettings && TestSettings->GetUIScalePercent() == 100;
					},
					KeyTimeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(IsFocused(FindSettings()->GetResetUIScaleButtonForTests())));
					});
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Up);
					})
				.Until(
					TEXT("the way back up reaches the scale slider"),
					[]()
					{
						return IsFocused(FindSettings()->GetUIScaleSliderForTests());
					},
					KeyTimeout);
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Up);
					})
				.Until(
					TEXT("the way back up reaches Reduced motion"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::ReducedMotion;
					},
					KeyTimeout);
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Up);
					})
				.Until(
					TEXT("the way back up reaches V-sync"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::VSync;
					},
					KeyTimeout)
				.Then(
					[this]()
					{
						LargeScale.Reset();
						FindSettings()->DeactivateWidget();
					});
		}

		TEST_METHOD(UIScaleAndResetRespondToMouse)
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			TestCommandBuilder.Then(
				[this]()
				{
					TestSettings = MakeTestSettings();
					FindSettings()->UseSettingsForTests(TestSettings);
					TestSettings->SetUIScalePercent(100);
					LargeScale = MakeShared<FScopedLargeScale>();
					SendKey(EKeys::LeftShift);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					FocusWidget(FindSettings()->GetUIScaleSliderForTests());
				});
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						ClickWidget(FindSettings()->GetUIScaleSliderForTests(), 0.75f);
					})
				.Until(
					TEXT("a mouse click changes the scale"),
					[this]()
					{
						return TestSettings && TestSettings->GetUIScalePercent() >= 130;
					},
					KeyTimeout)
				.Then(
					[]()
					{
						FocusWidget(FindSettings()->GetResetUIScaleButtonForTests());
					});
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						ClickWidget(FindSettings()->GetResetUIScaleButtonForTests(), 0.5f);
					})
				.Until(
					TEXT("the mouse reset restores 100 percent"),
					[this]()
					{
						return TestSettings && TestSettings->GetUIScalePercent() == 100;
					},
					KeyTimeout)
				.Then(
					[this]()
					{
						LargeScale.Reset();
						FindSettings()->DeactivateWidget();
					});
		}

		/** Opens the settings with the focus on Reduced motion, the row above the scale, and the scale in view. */
		void OpenAboveTheScale()
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			TestCommandBuilder.Then(
				[this]()
				{
					TestSettings = MakeTestSettings();
					FindSettings()->UseSettingsForTests(TestSettings);
					UnlitHandleColor = FindSettings()->GetUIScaleSliderForTests()->GetSliderHandleColor();
					SendKey(EKeys::LeftShift);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					FocusWidget(FindSettings()->GetUIScaleSliderForTests());
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					FocusRow(EVestigeSettingRowId::ReducedMotion);
				});
			WaitFrames();
		}

		/** Expects the focus on the slider and the scale lit as a focused row is, with the row above unlit. */
		void ExpectTheScaleLit()
		{
			WaitForFocusOn(TEXT("the focus is on the scale slider"),
				[]() -> const UWidget*
				{
					return FindSettings()->GetUIScaleSliderForTests();
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(FindScaleColor().IsSet()));
					ASSERT_THAT(IsTrue(FindScaleColor() == LitRowColor));
					ASSERT_THAT(IsTrue(FindRowColor(EVestigeSettingRowId::ReducedMotion) == UnlitRowColor));

					// The handle has the highlight's own hue, so it darkens to stand out on it.
					const FLinearColor Handle = FindSettings()->GetUIScaleSliderForTests()->GetSliderHandleColor();
					ASSERT_THAT(IsTrue(Handle.GetLuminance() < UnlitHandleColor.GetLuminance()));
				});
		}

		/** Expects the focus on Reduced motion and the scale unlit as the other rows are. Notes both looks for ExpectTheScaleLit. */
		void ExpectTheRowAboveTheScaleLit()
		{
			WaitForFocusOn(TEXT("the focus is on Reduced motion"),
				[]() -> const UWidget*
				{
					return FindSettings()->GetRowForTests(EVestigeSettingRowId::ReducedMotion);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					LitRowColor = FindRowColor(EVestigeSettingRowId::ReducedMotion);
					UnlitRowColor = FindRowColor(EVestigeSettingRowId::VSync);
					ASSERT_THAT(IsTrue(LitRowColor.IsSet() && UnlitRowColor.IsSet() && LitRowColor != UnlitRowColor));
					ASSERT_THAT(IsTrue(FindScaleColor().IsSet()));
					ASSERT_THAT(IsTrue(FindScaleColor() == UnlitRowColor));
					ASSERT_THAT(IsTrue(FindSettings()->GetUIScaleSliderForTests()->GetSliderHandleColor() == UnlitHandleColor));
				});
		}

		TEST_METHOD(TheKeysLightTheScaleWhileTheSliderHasTheFocus)
		{
			OpenAboveTheScale();
			ExpectTheRowAboveTheScaleLit();
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::Down);
				});
			ExpectTheScaleLit();
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::Down);
				});
			WaitForFocusOn(TEXT("the focus is on Reset"),
				[]() -> const UWidget*
				{
					return FindSettings()->GetResetUIScaleButtonForTests();
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(FindScaleColor() == UnlitRowColor));
					SendKey(EKeys::Up);
				});
			ExpectTheScaleLit();
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::Up);
				});
			ExpectTheRowAboveTheScaleLit();
		}

		TEST_METHOD(AClickLightsTheScaleWhileTheSliderHasTheFocus)
		{
			OpenAboveTheScale();
			ExpectTheRowAboveTheScaleLit();
			TestCommandBuilder.Then(
				[]()
				{
					ClickWidget(FindSettings()->GetUIScaleSliderForTests(), 0.75f);
				});
			ExpectTheScaleLit();
			TestCommandBuilder.Then(
				[]()
				{
					// On the row's label, clear of its arrows.
					ClickWidget(FindSettings()->GetRowForTests(EVestigeSettingRowId::ReducedMotion), 0.1f);
				});
			ExpectTheRowAboveTheScaleLit();
		}

		TEST_METHOD(UIScaleRespondsToThePadAndResetKeepsFocus)
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			TestCommandBuilder
				.Then(
					[this]()
					{
						TestSettings = MakeTestSettings();
						TestSettings->SetUIScalePercent(60);
						FindSettings()->UseSettingsForTests(TestSettings);
						UAnalogSlider* Slider = FindSettings()->GetUIScaleSliderForTests();
						const APlayerController* Controller = FindController();
						const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
						ASSERT_THAT(IsTrue(Slider && LocalPlayer && FSlateApplication::IsInitialized()));
						FSlateApplication::Get().SetUserFocus(LocalPlayer->GetControllerId(), Slider->GetCachedWidget());
					})
				.Until(
					TEXT("the UI scale slider has focus"),
					[]()
					{
						return IsFocused(FindSettings()->GetUIScaleSliderForTests());
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Left);
					});
			WaitFrames();
			TestCommandBuilder
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(TestSettings && TestSettings->GetUIScalePercent() == 60));
					})
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Right);
					})
				.Until(
					TEXT("the slider increases UI scale by one step"),
					[this]()
					{
						return TestSettings && TestSettings->GetUIScalePercent() == 70;
					},
					KeyTimeout)
				.Then(
					[this]()
					{
						const APlayerController* Controller = FindController();
						const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
						UVestigeSettingButton* Reset = FindSettings()->GetResetUIScaleButtonForTests();
						ASSERT_THAT(IsTrue(LocalPlayer && Reset));
						FSlateApplication::Get().SetUserFocus(LocalPlayer->GetControllerId(), Reset->GetCachedWidget());
					})
				.Until(
					TEXT("reset has focus and the pad's cursor"),
					[]()
					{
						const UWidget* Reset = FindSettings()->GetResetUIScaleButtonForTests();
						return IsFocused(Reset) && IsPadCursorOn(Reset);
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_FaceButton_Bottom);
					})
				.Until(
					TEXT("reset restores 100 percent"),
					[this]()
					{
						return TestSettings && TestSettings->GetUIScalePercent() == 100;
					},
					KeyTimeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(IsFocused(FindSettings()->GetResetUIScaleButtonForTests())));
						FindSettings()->DeactivateWidget();
					});
		}

		TEST_METHOD(TheSettingsHoldTheClock)
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			TestCommandBuilder
				.Until(
					TEXT("the clock is held"),
					[]()
					{
						const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
						return Clock && Clock->IsHeld();
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Escape);
					})
				.Until(
					TEXT("the clock runs again"),
					[]()
					{
						const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
						return Clock && !Clock->IsHeld();
					},
					KeyTimeout);
		}

		TEST_METHOD(HoldingUseIntoTheSettingsLetsGo)
		{
			StartFromAClosedGame();
			TestCommandBuilder
				.Then(
					[this]()
					{
						// The first key on the keyboard or mouse that the farmer's use action has.
						const AVestigePlayerCharacter* Farmer = FindFarmer();
						const UVestigeInputConfig* Config = Farmer->GetInputConfigForTests();
						ASSERT_THAT(IsNotNull(Config));
						const UInputAction* UseAction = Config->FindNativeInputActionForTag(VestigeGameplayTags::Input_UseTool, true);
						ASSERT_THAT(IsNotNull(UseAction));
						for (const FVestigeMappingContextAndPriority& Entry : Farmer->GetMappingContextsForTests())
						{
							for (const FEnhancedActionKeyMapping& Mapping :
								Entry.MappingContext ? Entry.MappingContext->GetMappings() : TArray<FEnhancedActionKeyMapping>())
							{
								if (Mapping.Action == UseAction && !Mapping.Key.IsGamepadKey() && !UseKey.IsValid())
								{
									UseKey = Mapping.Key;
								}
							}
						}
						ASSERT_THAT(IsTrue(UseKey.IsValid()));
						SendKeyDown(UseKey);
					})
				.Until(
					TEXT("the farmer is using the tool"),
					[]()
					{
						const UFarmingComponent* Farming = FindFarmer()->FindComponentByClass<UFarmingComponent>();
						return Farming && Farming->IsToolUseHeld();
					},
					KeyTimeout)
				.Then(
					[]()
					{
						FindController()->GetHUD<AVestigeHUD>()->ShowSettings();
					})
				.Until(
					TEXT("the settings are open"),
					[]()
					{
						return IsSettingsOpen();
					},
					KeyTimeout)
				.Until(
					TEXT("Common UI let the use key go"),
					[]()
					{
						const UFarmingComponent* Farming = FindFarmer()->FindComponentByClass<UFarmingComponent>();
						return Farming && !Farming->IsToolUseHeld();
					},
					KeyTimeout)
				.Then(
					[this]()
					{
						// The key is still down in the player's hand; let it up and close the screen for the next method.
						SendKeyUp(UseKey);
						FindSettings()->DeactivateWidget();
					})
				.Until(
					TEXT("the settings are closed"),
					[]()
					{
						return !IsSettingsOpen();
					},
					KeyTimeout);
		}

		TEST_METHOD(FAppliesAPendingDisplay) { ExpectKeyToApply(EKeys::F); }

		TEST_METHOD(GamepadXAppliesAPendingDisplay) { ExpectKeyToApply(EKeys::Gamepad_FaceButton_Left); }

		TEST_METHOD(EnterOnKeepKeeps)
		{
			ExpectKeyToApply(EKeys::F);
			TestCommandBuilder.Then(
				[]()
				{
					SendKeyDown(EKeys::Enter);
				});
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKeyUp(EKeys::Enter);
					})
				.Until(
					TEXT("Enter on Keep ended the confirm"),
					[]()
					{
						return !FindSettings()->IsConfirmingDisplay();
					},
					KeyTimeout);
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					// Kept: no revert, and the mode stays.
					ASSERT_THAT(IsTrue(IsSettingsOpen()));
					ASSERT_THAT(IsTrue(TestSettings->GetFullscreenMode() == EWindowMode::Windowed));
					ASSERT_THAT(IsFalse(TestSettings->HasUnkeptDisplay()));
					ASSERT_THAT(IsTrue(TestSettings->DisplayApplyCount == 1));
				});
		}

		TEST_METHOD(GamepadBRevertsDuringTheConfirm) { ExpectKeyToRevert(EKeys::Gamepad_FaceButton_Right); }

		TEST_METHOD(EscapeRevertsDuringTheConfirmAndTheScreenStaysOpen) { ExpectKeyToRevert(EKeys::Escape); }

		/** A left click on the dim beside the panel, where no row or button is. */
		static void ClickOutsideThePanel() { ClickWidget(FindSettings(), 0.03f); }

		TEST_METHOD(AClickOutsideThePanelKeepsTheRowsFocus)
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			TestCommandBuilder.Then(
				[this]()
				{
					TestSettings = MakeTestSettings();
					FindSettings()->UseSettingsForTests(TestSettings);
					// Back to the keyboard now: the change of input type asks for the desired focus again, which is the first row.
					SendKey(EKeys::LeftShift);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					FocusRow(EVestigeSettingRowId::MusicVolume);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(FindFocusedRow() == EVestigeSettingRowId::MusicVolume));
					ClickOutsideThePanel();
				});
			WaitFrames();
			TestCommandBuilder
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(IsSettingsOpen()));
						ASSERT_THAT(IsTrue(FindFocusedRow() == EVestigeSettingRowId::MusicVolume));
						ASSERT_THAT(IsTrue(TestSettings->GetVolumePercent(EVestigeVolumeCategory::Music) == 100));
						ASSERT_THAT(IsFalse(FindSettings()->HasPendingDisplay()));
						SendKey(EKeys::Down);
					})
				.Until(
					TEXT("Down moves on to the effects volume"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::EffectsVolume;
					},
					KeyTimeout);
		}

		TEST_METHOD(AClickOutsideThePanelKeepsTheConfirmsFocus)
		{
			ExpectKeyToApply(EKeys::F);
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					ClickOutsideThePanel();
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsSettingsOpen()));
					ASSERT_THAT(IsTrue(FindSettings()->IsConfirmingDisplay()));
					ASSERT_THAT(IsTrue(IsFocused(FindSettings()->GetKeepButtonForTests())));
					ASSERT_THAT(IsTrue(TestSettings->GetFullscreenMode() == EWindowMode::Windowed));
					ASSERT_THAT(IsTrue(TestSettings->DisplayApplyCount == 1));
					SendKeyDown(EKeys::Enter);
				});
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKeyUp(EKeys::Enter);
					})
				.Until(
					TEXT("Enter still reaches Keep"),
					[]()
					{
						return !FindSettings()->IsConfirmingDisplay();
					},
					KeyTimeout)
				.Then(
					[this]()
					{
						ASSERT_THAT(IsFalse(TestSettings->HasUnkeptDisplay()));
					});
		}

		TEST_METHOD(TheDpadDownReachesApplyWhileAChangeIsPending)
		{
			OpenWithAPendingDisplay();
			// Windowed enables Resolution. Reduced motion and the scale controls sit between V-sync and Apply.
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Down);
					})
				.Until(
					TEXT("the focus reached the resolution row"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::Resolution;
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Down);
					})
				.Until(
					TEXT("the focus reached V-sync"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::VSync;
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Down);
					})
				.Until(
					TEXT("the focus reached Reduced motion"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::ReducedMotion;
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Down);
					})
				.Until(
					TEXT("the focus reached UI scale"),
					[]()
					{
						return IsFocused(FindSettings()->GetUIScaleSliderForTests());
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Down);
					})
				.Until(
					TEXT("the focus reached reset"),
					[]()
					{
						return IsFocused(FindSettings()->GetResetUIScaleButtonForTests());
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Down);
					})
				.Until(
					TEXT("the focus reached Apply"),
					[]()
					{
						return IsFocused(FindSettings()->GetApplyButtonForTests());
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Up);
					})
				.Until(
					TEXT("up from Apply reaches reset"),
					[]()
					{
						return IsFocused(FindSettings()->GetResetUIScaleButtonForTests());
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Up);
					})
				.Until(
					TEXT("up reaches UI scale"),
					[]()
					{
						return IsFocused(FindSettings()->GetUIScaleSliderForTests());
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Up);
					})
				.Until(
					TEXT("up reaches Reduced motion"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::ReducedMotion;
					},
					KeyTimeout)
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Up);
					})
				.Until(
					TEXT("up reaches V-sync"),
					[]()
					{
						return FindFocusedRow() == EVestigeSettingRowId::VSync;
					},
					KeyTimeout);
		}

		/** Waits until the widget Find returns has the focus. */
		void WaitForFocusOn(const TCHAR* What, TFunction<const UWidget*()> Find)
		{
			TestCommandBuilder.Until(
				What,
				[Find]()
				{
					return IsFocused(Find());
				},
				KeyTimeout);
		}

		void WaitForClosedSettings()
		{
			TestCommandBuilder.Until(
				TEXT("the settings closed"),
				[]()
				{
					return !IsSettingsOpen();
				},
				KeyTimeout);
		}

		/** From Reset UI scale with nothing pending: Down reaches Back, Up returns, and Confirm on Back closes. */
		void ExpectKeysToReachBackAndClose(const FKey& Down, const FKey& Up, const FKey& Confirm)
		{
			TestCommandBuilder.Then(
				[]()
				{
					FocusWidget(FindSettings()->GetResetUIScaleButtonForTests());
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[Down]()
				{
					SendKey(Down);
				});
			WaitForFocusOn(TEXT("down from reset reaches Back"),
				[]() -> const UWidget*
				{
					return FindBackButton();
				});
			TestCommandBuilder.Then(
				[Up]()
				{
					SendKey(Up);
				});
			WaitForFocusOn(TEXT("up from Back reaches reset"),
				[]() -> const UWidget*
				{
					return FindSettings()->GetResetUIScaleButtonForTests();
				});
			TestCommandBuilder.Then(
				[Down]()
				{
					SendKey(Down);
				});
			WaitForFocusOn(TEXT("down reaches Back again"),
				[]() -> const UWidget*
				{
					return FindBackButton();
				});
			// The pad's accept button clicks at the cursor, which follows the focus a frame later.
			WaitFrames();
			TestCommandBuilder.Then(
				[Confirm]()
				{
					SendKey(Confirm);
				});
			WaitForClosedSettings();
		}

		TEST_METHOD(TheDpadReachesBackAndAClosesTheSettings)
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			ExpectKeysToReachBackAndClose(EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_FaceButton_Bottom);
		}

		TEST_METHOD(TheArrowKeysReachBackAndEnterClosesTheSettings)
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			// The first keyboard key after a pad one switches Common UI's input type and moves the focus to the first row.
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::LeftShift);
				});
			WaitFrames();
			ExpectKeysToReachBackAndClose(EKeys::Down, EKeys::Up, EKeys::Enter);
		}

		TEST_METHOD(BackIsBesideApplyWhileAChangeIsPending)
		{
			OpenWithAPendingDisplay();
			TestCommandBuilder.Then(
				[]()
				{
					FocusWidget(FindSettings()->GetApplyButtonForTests());
				});
			WaitFrames();
			// Whichever side Back is on: try right, and left when the focus stayed.
			TestCommandBuilder.Then(
				[this]()
				{
					SideKey = EKeys::Gamepad_DPad_Right;
					SendKey(SideKey);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					if (!IsFocused(FindBackButton()))
					{
						SideKey = EKeys::Gamepad_DPad_Left;
						SendKey(SideKey);
					}
				});
			WaitForFocusOn(TEXT("Back is beside Apply"),
				[]() -> const UWidget*
				{
					return FindBackButton();
				});
			TestCommandBuilder.Then(
				[this]()
				{
					SendKey(SideKey == EKeys::Gamepad_DPad_Right ? EKeys::Gamepad_DPad_Left : EKeys::Gamepad_DPad_Right);
				});
			WaitForFocusOn(TEXT("the way back reaches Apply"),
				[]() -> const UWidget*
				{
					return FindSettings()->GetApplyButtonForTests();
				});
		}

		TEST_METHOD(ResetLeadsToBackAgainOnceThePendingChangeIsUndone)
		{
			OpenWithAPendingDisplay();
			// The row still has the focus: a step the other way takes the change back, and Apply is disabled again.
			TestCommandBuilder
				.Then(
					[]()
					{
						SendKey(EKeys::Gamepad_DPad_Left);
					})
				.Until(
					TEXT("nothing is pending"),
					[]()
					{
						return !FindSettings()->HasPendingDisplay();
					},
					KeyTimeout)
				.Then(
					[]()
					{
						FocusWidget(FindSettings()->GetResetUIScaleButtonForTests());
					});
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::Gamepad_DPad_Down);
				});
			WaitForFocusOn(TEXT("down from reset reaches Back"),
				[]() -> const UWidget*
				{
					return FindBackButton();
				});
		}

		TEST_METHOD(AClickOnBackClosesTheSettings)
		{
			StartFromAClosedGame();
			OpenWithTheRequest();
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::LeftShift);
				});
			WaitFrames();
			TestCommandBuilder
				.Then(
					[]()
					{
						// The button is below the rows, so it may need scrolling into view; focusing it does that.
						FocusWidget(FindBackButton());
					})
				.Until(
					TEXT("there is a Back button"),
					[]()
					{
						return FindBackButton() != nullptr;
					},
					KeyTimeout);
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					ClickWidget(FindBackButton(), 0.5f);
				});
			WaitForClosedSettings();
		}

		FKey SideKey;
		FKey UseKey;
	};
} // namespace VestigeSettingsInputTests

#endif // WITH_DEV_AUTOMATION_TESTS
