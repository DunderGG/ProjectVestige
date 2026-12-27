// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CommonActivatableWidget.h"
#include "CommonButtonBase.h"
#include "CQTest.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Save/VestigeSaveGame.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Paths.h"
#include "Player/VestigePlayerCharacter.h"
#include "Tests/VestigeTestGame.h"
#include "Tests/VestigeTestSlate.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeBagWidget.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigePauseMenuWidget.h"
#include "UI/VestigeSettingsWidget.h"
#include "UI/VestigeTitleWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigePauseMenuInputTests
{
	using VestigeTestGame::FindGameWorld;
	using VestigeTestGame::FSaveFiles;
	using VestigeTestGame::ReadSaveFiles;
	using VestigeTestSlate::PointOn;
	using VestigeTestSlate::SendClick;
	using VestigeTestSlate::SendKey;

	const FTimespan SetupTimeout = FTimespan::FromSeconds(15.0);
	/** How long a key or a click gets to do its work. A bug shows as this running out, so it is short. */
	const FTimespan KeyTimeout = FTimespan::FromSeconds(3.0);
	/** Frames for Common UI to switch its input mode and for Slate to paint what changed. */
	constexpr int32 SettleFrames = 10;
	constexpr TCHAR MenuContextPath[] = TEXT("/Game/Vestige/Input/IMC_Menu.IMC_Menu");

	const APlayerController* FindController()
	{
		const UWorld* World = FindGameWorld();
		return World ? World->GetFirstPlayerController() : nullptr;
	}

	/** The widget of a class the game made, or none before the first one. */
	template <typename T> T* FindScreen()
	{
		const UWorld* World = FindGameWorld();
		for (TObjectIterator<T> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World)
			{
				return *It;
			}
		}
		return nullptr;
	}

	template <typename T> bool IsOpen()
	{
		const T* Screen = FindScreen<T>();
		return Screen && Screen->IsActivated();
	}

	UWidget* Choice(FName Name)
	{
		const UVestigePauseMenuWidget* Menu = FindScreen<UVestigePauseMenuWidget>();
		return Menu ? Menu->GetWidgetFromName(Name) : nullptr;
	}

	bool IsShown(FName Name)
	{
		const UWidget* Widget = Choice(Name);
		return Widget && Widget->GetVisibility() != ESlateVisibility::Collapsed;
	}

	bool IsPainted(FName Name)
	{
		const UWidget* Widget = Choice(Name);
		return Widget && Widget->GetCachedGeometry().GetLocalSize().X > 0.;
	}

	bool IsFocused(const UWidget* Widget)
	{
		const int32 User = VestigeTestSlate::FindUserIndex();
		const TSharedPtr<SWidget> Cached = Widget ? Widget->GetCachedWidget() : nullptr;
		return Cached && User != INDEX_NONE
			&& (FSlateApplication::Get().GetUserFocusedWidget(User) == Cached
				|| FSlateApplication::Get().HasUserFocusedDescendants(Cached.ToSharedRef(), User));
	}

	/** On the pad, the accept button clicks at the hidden cursor, which follows the focus a frame later. */
	bool IsPadCursorOn(const UWidget* Widget)
	{
		const int32 User = VestigeTestSlate::FindUserIndex();
		if (!Widget || User == INDEX_NONE)
		{
			return false;
		}
		const TSharedPtr<FSlateUser> SlateUser = FSlateApplication::Get().GetUser(User);
		return SlateUser && Widget->GetCachedGeometry().IsUnderLocation(SlateUser->GetCursorPosition());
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

	bool IsClockHeld()
	{
		const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(FindGameWorld());
		return Clock && Clock->IsHeld();
	}

	bool IsHotbarShown()
	{
		const UVestigeHudWidget* Hud = FindScreen<UVestigeHudWidget>();
		const UWidget* Hotbar = Hud ? Hud->GetWidgetFromName(TEXT("Hotbar")) : nullptr;
		return Hotbar && Hotbar->GetVisibility() != ESlateVisibility::Collapsed;
	}

	constexpr TCHAR FarmMap[] = TEXT("/Game/Maps/L_Farm");
	constexpr TCHAR TitleMap[] = TEXT("/Game/Maps/L_Title");

	bool IsOnMap(const TCHAR* Map)
	{
		const UWorld* World = FindGameWorld();
		return World && World->HasBegunPlay() && World->GetOutermost()->GetName() == Map;
	}

	/** Whether the title is open with the focus on Continue. */
	bool IsTitleOnContinue()
	{
		const UVestigeTitleWidget* Title = FindScreen<UVestigeTitleWidget>();
		return IsOnMap(TitleMap) && Title && IsFocused(Title->GetWidgetFromName(TEXT("ContinueButton")));
	}

	/** Counts the log lines that say the player quit. */
	class FQuitLines : public FOutputDevice
	{
	public:
		int32 Count = 0;

		virtual void Serialize(const TCHAR* Message, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			if (FCString::Strstr(Message, TEXT("The player quit from the pause menu")))
			{
				++Count;
			}
		}
	};

	/**
	 * Keys and clicks on the pause menu in the running game, sent through Slate as a player's are. Runs only in an off-screen game
	 * (Tools/Verify-Vestige.ps1 -Game).
	 */
	TEST_CLASS_WITH_FLAGS(PauseMenuInput, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		int32 FramesWaited = 0;
		/** Quits to the desktop asked of the HUD, and quits to the title. */
		int32 QuitRequests = 0;
		int32 TitleRequests = 0;
		/** A save this test wrote, and the engine bit it set, both undone after it. */
		bool bSeededSave = false;
		bool bSetTearingDown = false;
		/** Frames of a watched stretch in which the clock ran or the hotbar showed. */
		int32 Slips = 0;
		int32 WatchedFrames = 0;

		AFTER_EACH()
		{
			UWorld* World = FindGameWorld();
			if (bSetTearingDown && World)
			{
				World->bIsTearingDown = false;
			}
			if (bSeededSave && VestigeTestGame::IsVerifierSaveDirectory())
			{
				UGameplayStatics::DeleteGameInSlot(UVestigeSaveGame::SlotNames[1], UVestigeSaveGame::UserIndex);
			}
		}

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

		/** Sends Key when its step runs. */
		void Press(const FKey& Key)
		{
			TestCommandBuilder.Then(
				[Key]()
				{
					SendKey(Key);
				});
		}

		void WaitUntil(const TCHAR* What, TFunction<bool()> Condition, FTimespan Timeout = KeyTimeout)
		{
			TestCommandBuilder.Until(What, MoveTemp(Condition), Timeout);
		}

		/** Waits until Name has the focus and, on the pad, the cursor. */
		void WaitForFocus(FName Name, bool bPad = false)
		{
			WaitUntil(TEXT("the choice has the focus"),
				[Name, bPad]()
				{
					return IsFocused(Choice(Name)) && (!bPad || IsPadCursorOn(Choice(Name)));
				});
		}

		/** Waits for the farmer and the menu key, closes what an earlier method left open and lets Common UI settle. */
		void StartFromAClosedGame()
		{
			// A method before this one may have left the title open.
			TestCommandBuilder.Then(
				[]()
				{
					UWorld* World = FindGameWorld();
					if (World && World->GetOutermost()->GetName() != FarmMap)
					{
						UGameplayStatics::OpenLevel(World, FarmMap);
					}
				});
			WaitUntil(
				TEXT("the farmer is in the game and the menu key is mapped"),
				[]()
				{
					const APlayerController* Controller = FindController();
					const UEnhancedInputLocalPlayerSubsystem* Input = FindInputSubsystem();
					const UInputMappingContext* Menu = LoadObject<UInputMappingContext>(nullptr, MenuContextPath);
					return IsOnMap(FarmMap) && Controller && Controller->GetPawn() && Input && Menu && Input->HasMappingContext(Menu);
				},
				SetupTimeout);
			// The settings first: closing them opens the pause menu below.
			TestCommandBuilder.Then(
				[]()
				{
					if (IsOpen<UVestigeSettingsWidget>())
					{
						FindScreen<UVestigeSettingsWidget>()->DeactivateWidget();
					}
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					if (IsOpen<UVestigePauseMenuWidget>())
					{
						FindScreen<UVestigePauseMenuWidget>()->DeactivateWidget();
					}
					if (IsOpen<UVestigeBagWidget>())
					{
						FindScreen<UVestigeBagWidget>()->DeactivateWidget();
					}
				});
			WaitUntil(
				TEXT("every screen is closed"),
				[]()
				{
					return !IsOpen<UVestigeSettingsWidget>() && !IsOpen<UVestigePauseMenuWidget>() && !IsOpen<UVestigeBagWidget>();
				},
				SetupTimeout);
			WaitFrames();
		}

		/**
		 * Common UI gives the focus back to the screen's choice a frame after the player changes between the keys and the pad, so
		 * change first, with a key nothing is bound to.
		 */
		void PickUp(const FKey& Unbound)
		{
			Press(Unbound);
			WaitFrames();
		}

		/** Opens the menu with Key in play and waits until it has its keys and the focus on Continue. */
		void OpenTheMenu(const FKey& Key = EKeys::Escape)
		{
			StartFromAClosedGame();
			PickUp(Key.IsGamepadKey() ? EKeys::Gamepad_RightShoulder : EKeys::LeftShift);
			Press(Key);
			WaitUntil(TEXT("the pause menu is open with its keys"),
				[]()
				{
					return IsOpen<UVestigePauseMenuWidget>() && HasScreenKeys(FindScreen<UVestigePauseMenuWidget>());
				});
			WaitForFocus(TEXT("ContinueButton"), Key.IsGamepadKey());
			WaitFrames();
		}

		/**
		 * The pad's accept button clicks at the hidden cursor, so a page that just changed has to be painted first. A player is never
		 * that fast.
		 */
		void PressAccept()
		{
			WaitFrames();
			Press(EKeys::Gamepad_FaceButton_Bottom);
		}

		void WaitForTheMenuToClose()
		{
			WaitUntil(TEXT("the pause menu closed"),
				[]()
				{
					return !IsOpen<UVestigePauseMenuWidget>();
				});
			WaitFrames();
		}

		void ExpectKeyToCloseTheMenu(const FKey& OpenKey, const FKey& CloseKey)
		{
			OpenTheMenu(OpenKey);
			TestCommandBuilder.Then(
				[this, CloseKey]()
				{
					ASSERT_THAT(IsTrue(IsClockHeld()));
					ASSERT_THAT(IsFalse(IsHotbarShown()));
					SendKey(CloseKey);
				});
			// The key that closes it mustn't open it again, or open anything else.
			WaitForTheMenuToClose();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsFalse(IsOpen<UVestigePauseMenuWidget>()));
					ASSERT_THAT(IsFalse(IsOpen<UVestigeSettingsWidget>()));
					ASSERT_THAT(IsFalse(IsClockHeld()));
					ASSERT_THAT(IsTrue(IsHotbarShown()));
				});
		}

		TEST_METHOD(EscapeOpensAndClosesTheMenu) { ExpectKeyToCloseTheMenu(EKeys::Escape, EKeys::Escape); }

		TEST_METHOD(GamepadMenuOpensAndClosesTheMenu)
		{
			ExpectKeyToCloseTheMenu(EKeys::Gamepad_Special_Right, EKeys::Gamepad_Special_Right);
		}

		TEST_METHOD(GamepadBClosesTheMenu) { ExpectKeyToCloseTheMenu(EKeys::Gamepad_Special_Right, EKeys::Gamepad_FaceButton_Right); }

		/** Opens the menu and chooses Settings, with the keyboard or the pad. */
		void OpenTheSettingsFromTheMenu(bool bPad)
		{
			OpenTheMenu(bPad ? EKeys::Gamepad_Special_Right : EKeys::Escape);
			Press(bPad ? EKeys::Gamepad_DPad_Down : EKeys::Down);
			WaitForFocus(TEXT("SettingsButton"), bPad);
			Press(bPad ? EKeys::Gamepad_FaceButton_Bottom : EKeys::Enter);
			WaitUntil(
				TEXT("the settings are open with their keys and the focus"),
				[]()
				{
					const UVestigeSettingsWidget* Settings = FindScreen<UVestigeSettingsWidget>();
					const int32 User = VestigeTestSlate::FindUserIndex();
					return IsOpen<UVestigeSettingsWidget>() && HasScreenKeys(Settings) && User != INDEX_NONE && Settings->GetCachedWidget()
						&& FSlateApplication::Get().HasUserFocusedDescendants(Settings->GetCachedWidget().ToSharedRef(), User);
				},
				SetupTimeout);
			WaitFrames();
		}

		/** One press of Key in the settings comes back to the menu, on Settings. */
		void ExpectKeyToReturnToTheMenu(const FKey& Key, bool bPad)
		{
			OpenTheSettingsFromTheMenu(bPad);
			Press(Key);
			WaitUntil(TEXT("the settings closed"),
				[]()
				{
					return !IsOpen<UVestigeSettingsWidget>();
				});
			WaitForFocus(TEXT("SettingsButton"), bPad);
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsOpen<UVestigePauseMenuWidget>()));
					ASSERT_THAT(IsTrue(IsShown(TEXT("ChoicesPanel"))));
					ASSERT_THAT(IsFalse(IsOpen<UVestigeSettingsWidget>()));
				});
		}

		TEST_METHOD(EscapeInSettingsReturnsToTheMenu) { ExpectKeyToReturnToTheMenu(EKeys::Escape, false); }

		TEST_METHOD(GamepadMenuInSettingsReturnsToTheMenu) { ExpectKeyToReturnToTheMenu(EKeys::Gamepad_Special_Right, true); }

		TEST_METHOD(GamepadBInSettingsReturnsToTheMenu) { ExpectKeyToReturnToTheMenu(EKeys::Gamepad_FaceButton_Right, true); }

		/** Like WaitUntil, but notes every frame it waits in which the clock ran or the hotbar showed. */
		void Watch(const TCHAR* What, TFunction<bool()> Condition)
		{
			WaitUntil(What,
				[this, Condition]()
				{
					++WatchedFrames;
					Slips += !IsClockHeld() || IsHotbarShown() ? 1 : 0;
					return Condition();
				});
		}

		void WatchFrames()
		{
			TestCommandBuilder.Then(
				[this]()
				{
					FramesWaited = 0;
				});
			Watch(TEXT("a few watched frames"),
				[this]()
				{
					return ++FramesWaited > SettleFrames;
				});
		}

		TEST_METHOD(TheClockAndTheHotbarStayHeldThroughSettings)
		{
			OpenTheMenu();
			WatchFrames();
			Press(EKeys::Down);
			Watch(TEXT("Settings has the focus"),
				[]()
				{
					return IsFocused(Choice(TEXT("SettingsButton")));
				});
			Press(EKeys::Enter);
			Watch(TEXT("the settings are open"),
				[]()
				{
					return IsOpen<UVestigeSettingsWidget>() && HasScreenKeys(FindScreen<UVestigeSettingsWidget>());
				});
			WatchFrames();
			Press(EKeys::Escape);
			Watch(TEXT("the menu has the focus again"),
				[]()
				{
					return !IsOpen<UVestigeSettingsWidget>() && IsFocused(Choice(TEXT("SettingsButton")));
				});
			WatchFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(WatchedFrames > 3 * SettleFrames));
					ASSERT_THAT(AreEqual(0, Slips));
				});
			Press(EKeys::Escape);
			WaitForTheMenuToClose();
			// The same two readings see the game running again, so the watch above could have failed.
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsFalse(IsClockHeld()));
					ASSERT_THAT(IsTrue(IsHotbarShown()));
				});
		}

		TEST_METHOD(EscapeFromEitherQuestionReturnsToItsChoice)
		{
			OpenTheMenu();
			Press(EKeys::Down);
			WaitForFocus(TEXT("SettingsButton"));
			for (const FName Quit : {FName(TEXT("QuitToTitleButton")), FName(TEXT("QuitToDesktopButton"))})
			{
				Press(EKeys::Down);
				WaitForFocus(Quit);
				Press(EKeys::Enter);
				WaitForFocus(TEXT("KeepPlayingButton"));
				Press(EKeys::Escape);
				WaitForFocus(Quit);
				WaitFrames();
				TestCommandBuilder.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(IsOpen<UVestigePauseMenuWidget>()));
						ASSERT_THAT(IsTrue(IsShown(TEXT("ChoicesPanel")) && !IsShown(TEXT("ConfirmPanel"))));
					});
			}
		}

		TEST_METHOD(TheGamepadAsksAndBacksOutOfQuit)
		{
			OpenTheMenu(EKeys::Gamepad_Special_Right);
			Press(EKeys::Gamepad_DPad_Down);
			WaitForFocus(TEXT("SettingsButton"), true);
			for (const FName Quit : {FName(TEXT("QuitToTitleButton")), FName(TEXT("QuitToDesktopButton"))})
			{
				Press(EKeys::Gamepad_DPad_Down);
				WaitForFocus(Quit, true);
				PressAccept();
				WaitForFocus(TEXT("KeepPlayingButton"), true);
				Press(EKeys::Gamepad_DPad_Down);
				WaitForFocus(TEXT("ConfirmQuitButton"), true);
				Press(EKeys::Gamepad_FaceButton_Right);
				WaitForFocus(Quit, true);
			}
			PressAccept();
			WaitForFocus(TEXT("KeepPlayingButton"), true);
			// Keep playing closes the menu.
			PressAccept();
			WaitForTheMenuToClose();
		}

		/** Counts quit requests in the HUD's place, so the test doesn't close or leave its own game. The HUD binds again at the next opening. */
		void CountQuitRequests()
		{
			TestCommandBuilder.Then(
				[this]()
				{
					UVestigePauseMenuWidget* Menu = FindScreen<UVestigePauseMenuWidget>();
					ASSERT_THAT(IsNotNull(Menu));
					ASSERT_THAT(IsTrue(Menu->OnQuitToDesktopRequested.IsBound() && Menu->OnQuitToTitleRequested.IsBound()));
					QuitRequests = 0;
					TitleRequests = 0;
					Menu->OnQuitToTitleRequested.BindLambda(
						[this]()
						{
							++TitleRequests;
						});
					Menu->OnQuitToDesktopRequested.BindLambda(
						[this]()
						{
							++QuitRequests;
						});
				});
		}

		void WaitForTheQuestion()
		{
			WaitUntil(TEXT("the question is painted"),
				[]()
				{
					return IsShown(TEXT("ConfirmPanel")) && IsPainted(TEXT("KeepPlayingButton")) && IsPainted(TEXT("ConfirmQuitButton"));
				});
			WaitFrames();
		}

		TEST_METHOD(AClickOnQuitAsksAndConfirmingRequestsTheQuit)
		{
			OpenTheMenu();
			CountQuitRequests();
			TestCommandBuilder.Then(
				[]()
				{
					SendClick(PointOn(Choice(TEXT("QuitToDesktopButton")), 0.5, 0.5), EKeys::LeftMouseButton);
				});
			WaitForTheQuestion();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(QuitRequests == 0));
					SendClick(PointOn(Choice(TEXT("ConfirmQuitButton")), 0.5, 0.5), EKeys::LeftMouseButton);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(AreEqual(1, QuitRequests));
				});
		}

		/** The painted place of a button. */
		static FBox2D PlaceOf(const UWidget* Widget) { return FBox2D(PointOn(Widget, 0.0, 0.0), PointOn(Widget, 1.0, 1.0)); }

		/** A quick double click on a quit, at a share of its height: the second press must never confirm. */
		void DoubleClickOnQuit(FName Quit, double DownShare)
		{
			OpenTheMenu();
			CountQuitRequests();
			const TSharedRef<FVector2D> Position = MakeShared<FVector2D>(FVector2D::ZeroVector);
			const TSharedRef<TArray<FBox2D>> Choices = MakeShared<TArray<FBox2D>>();
			const TSharedRef<FBox2D> DesktopPlace = MakeShared<FBox2D>(ForceInit);
			TestCommandBuilder.Then(
				[Position, Choices, DesktopPlace, Quit, DownShare]()
				{
					for (const TCHAR* Name :
						{TEXT("ContinueButton"), TEXT("SettingsButton"), TEXT("QuitToTitleButton"), TEXT("QuitToDesktopButton")})
					{
						Choices->Add(PlaceOf(Choice(Name)));
					}
					*DesktopPlace = PlaceOf(Choice(TEXT("QuitToDesktopButton")));
					*Position = PointOn(Choice(Quit), 0.5, DownShare);
					SendClick(*Position, EKeys::LeftMouseButton);
				});
			WaitForTheQuestion();
			TestCommandBuilder.Then(
				[this, Position, Choices, DesktopPlace]()
				{
					const FBox2D KeepPlaying = PlaceOf(Choice(TEXT("KeepPlayingButton")));
					ASSERT_THAT(IsTrue(KeepPlaying.Min.Equals(DesktopPlace->Min, 1.0) && KeepPlaying.Max.Equals(DesktopPlace->Max, 1.0)));
					// Wherever a choice was pressed, the confirming button isn't there.
					const FBox2D Confirm = PlaceOf(Choice(TEXT("ConfirmQuitButton")));
					for (const FBox2D& Place : *Choices)
					{
						ASSERT_THAT(IsFalse(Confirm.Intersect(Place)));
					}
					// A button clicks only while hovered, and the double-click press brings no move.
					VestigeTestSlate::SendMouseMove(*Position);
					VestigeTestSlate::SendMouseDoubleClickPress(*Position, EKeys::LeftMouseButton);
				});
			WaitFrames();
			const bool bOnKeepPlaying = Quit == TEXT("QuitToDesktopButton");
			TestCommandBuilder.Then(
				[this, bOnKeepPlaying]()
				{
					ASSERT_THAT(AreEqual(0, QuitRequests));
					ASSERT_THAT(AreEqual(0, TitleRequests));
					// From Quit to desktop, Keep playing took the second press: a press that hit nothing would pass too otherwise. From
					// Quit to title there is nothing under it, so the question stays.
					ASSERT_THAT(IsTrue(IsOpen<UVestigePauseMenuWidget>() != bOnKeepPlaying));
					if (!bOnKeepPlaying)
					{
						ASSERT_THAT(IsTrue(IsShown(TEXT("ConfirmPanel"))));
						ASSERT_THAT(IsTrue(IsFocused(Choice(TEXT("KeepPlayingButton")))));
						SendKey(EKeys::Down);
					}
				});
			if (!bOnKeepPlaying)
			{
				WaitForFocus(TEXT("ConfirmQuitButton"));
			}
		}

		TEST_METHOD(ADoubleClickOnEitherQuitDoesNotQuit)
		{
			for (const FName Quit : {FName(TEXT("QuitToTitleButton")), FName(TEXT("QuitToDesktopButton"))})
			{
				DoubleClickOnQuit(Quit, 0.5);
				DoubleClickOnQuit(Quit, 0.92);
			}
		}

		/** Clicks beside Name, at its height, with both mouse buttons. */
		static void ClickBeside(FName Name)
		{
			const FVector2D Position = PointOn(Choice(Name), -0.5, 0.5);
			SendClick(Position, EKeys::LeftMouseButton);
			SendClick(Position, EKeys::RightMouseButton);
		}

		TEST_METHOD(AClickBesideTheChoicesKeepsTheKeysWorking)
		{
			OpenTheMenu();
			Press(EKeys::Down);
			WaitForFocus(TEXT("SettingsButton"));
			TestCommandBuilder.Then(
				[]()
				{
					ClickBeside(TEXT("SettingsButton"));
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsOpen<UVestigePauseMenuWidget>()));
					ASSERT_THAT(IsTrue(IsFocused(Choice(TEXT("SettingsButton")))));
					SendKey(EKeys::Down);
				});
			WaitForFocus(TEXT("QuitToTitleButton"));
			Press(EKeys::Down);
			WaitForFocus(TEXT("QuitToDesktopButton"));
			Press(EKeys::Enter);
			WaitForFocus(TEXT("KeepPlayingButton"));
			WaitForTheQuestion();
			TestCommandBuilder.Then(
				[]()
				{
					ClickBeside(TEXT("KeepPlayingButton"));
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsShown(TEXT("ConfirmPanel"))));
					ASSERT_THAT(IsTrue(IsFocused(Choice(TEXT("KeepPlayingButton")))));
					SendKey(EKeys::Down);
				});
			WaitForFocus(TEXT("ConfirmQuitButton"));
		}

		TEST_METHOD(EscapeClosesTheBagWithoutOpeningTheMenu)
		{
			StartFromAClosedGame();
			TestCommandBuilder.Then(
				[]()
				{
					Cast<AVestigePlayerCharacter>(FindController()->GetPawn())->RequestBag();
				});
			WaitUntil(
				TEXT("the bag is open with its keys"),
				[]()
				{
					return IsOpen<UVestigeBagWidget>() && HasScreenKeys(FindScreen<UVestigeBagWidget>());
				},
				SetupTimeout);
			Press(EKeys::Escape);
			WaitUntil(TEXT("Escape closed the bag"),
				[]()
				{
					return !IsOpen<UVestigeBagWidget>();
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					// The key that closed the bag is the menu key too: it must close the bag and nothing more.
					ASSERT_THAT(IsFalse(IsOpen<UVestigePauseMenuWidget>()));
					ASSERT_THAT(IsFalse(IsOpen<UVestigeSettingsWidget>()));
					ASSERT_THAT(IsTrue(IsHotbarShown()));
				});
		}

		/**
		 * The HUD's real quit, without the game closing: the engine quits through the controller's player, which is taken away for
		 * the two presses. The save files are read before and after.
		 */
		TEST_METHOD(QuittingWritesNoSave)
		{
			ASSERT_THAT(IsTrue(
				VestigeTestGame::IsVerifierSaveDirectory(), TEXT("Only run PauseMenuInput in the verifier's disposable -Game directory.")));
			OpenTheMenu();
			TestCommandBuilder.Then(
				[this]()
				{
					APlayerController* Controller = FindGameWorld()->GetFirstPlayerController();
					UVestigePauseMenuWidget* Menu = FindScreen<UVestigePauseMenuWidget>();
					UCommonButtonBase* Quit = Cast<UCommonButtonBase>(Choice(TEXT("QuitToDesktopButton")));
					UCommonButtonBase* Confirm = Cast<UCommonButtonBase>(Choice(TEXT("ConfirmQuitButton")));
					ASSERT_THAT(IsTrue(Controller && Menu && Quit && Confirm && Menu->OnQuitToDesktopRequested.IsBound()));

					const FSaveFiles Before = ReadSaveFiles();
					FQuitLines Lines;
					GLog->AddOutputDevice(&Lines);
					Quit->OnClicked().Broadcast();
					// Only now: the menu moves the focus to the question, which needs the player.
					UPlayer* Player = Controller->Player;
					Controller->Player = nullptr;
					Confirm->OnClicked().Broadcast();
					// A second press before the game has closed does nothing.
					Confirm->OnClicked().Broadcast();
					Controller->Player = Player;
					GLog->Flush();
					GLog->RemoveOutputDevice(&Lines);

					ASSERT_THAT(AreEqual(1, Lines.Count));
					ASSERT_THAT(IsTrue(VestigeTestGame::AreSameFiles(Before, ReadSaveFiles())));
				});
		}

		/** Writes a farm for the title to offer, only in the verifier's own save directory. */
		void SeedASaveForTheTitle()
		{
			ASSERT_THAT(IsTrue(
				VestigeTestGame::IsVerifierSaveDirectory(), TEXT("Only run PauseMenuInput in the verifier's disposable -Game directory.")));
			TArray<uint8> Bytes;
			bSeededSave = true;
			ASSERT_THAT(IsTrue(VestigeTestGame::SeedFarm(Bytes)));
		}

		/** Opens the menu, chooses Quit to title and waits for the question, with the keyboard or the pad. */
		void AskToQuitToTitle(bool bPad)
		{
			OpenTheMenu(bPad ? EKeys::Gamepad_Special_Right : EKeys::Escape);
			Press(bPad ? EKeys::Gamepad_DPad_Down : EKeys::Down);
			WaitForFocus(TEXT("SettingsButton"), bPad);
			Press(bPad ? EKeys::Gamepad_DPad_Down : EKeys::Down);
			WaitForFocus(TEXT("QuitToTitleButton"), bPad);
			if (bPad)
			{
				PressAccept();
			}
			else
			{
				Press(EKeys::Enter);
			}
			WaitForFocus(TEXT("KeepPlayingButton"), bPad);
			WaitForTheQuestion();
		}

		/** Moves down to the confirming button and presses it, through the HUD's real binding. */
		void ConfirmTheQuestion(bool bPad)
		{
			Press(bPad ? EKeys::Gamepad_DPad_Down : EKeys::Down);
			WaitForFocus(TEXT("ConfirmQuitButton"), bPad);
			if (bPad)
			{
				PressAccept();
			}
			else
			{
				Press(EKeys::Enter);
			}
		}

		void WaitForTheTitle()
		{
			WaitUntil(
				TEXT("the title is open with the focus on Continue"),
				[]()
				{
					return IsTitleOnContinue();
				},
				SetupTimeout);
		}

		/** Waits for so long by the world's time, for something that must not happen. */
		void WaitSeconds(double Seconds)
		{
			const TSharedRef<double> Until = MakeShared<double>(0.0);
			TestCommandBuilder.Then(
				[Until, Seconds]()
				{
					*Until = FindGameWorld()->GetTimeSeconds() + Seconds;
				});
			WaitUntil(
				TEXT("a while has passed"),
				[Until]()
				{
					return FindGameWorld()->GetTimeSeconds() >= *Until;
				},
				SetupTimeout);
		}

		void ExpectConfirmingToOpenTheTitle(bool bPad)
		{
			SeedASaveForTheTitle();
			AskToQuitToTitle(bPad);
			ConfirmTheQuestion(bPad);
			// The farm waits a moment, for the confirm sound, with the clock held.
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsOnMap(FarmMap)));
					ASSERT_THAT(IsTrue(IsClockHeld()));
				});
			WaitForTheTitle();
		}

		TEST_METHOD(ConfirmingQuitToTitleOpensTheTitle) { ExpectConfirmingToOpenTheTitle(false); }

		TEST_METHOD(ConfirmingQuitToTitleWithThePadOpensTheTitle) { ExpectConfirmingToOpenTheTitle(true); }

		TEST_METHOD(ASecondPressWhileLeavingDoesNothing)
		{
			SeedASaveForTheTitle();
			AskToQuitToTitle(false);
			const TSharedRef<FVector2D> Confirm = MakeShared<FVector2D>(FVector2D::ZeroVector);
			const TSharedRef<double> Confirmed = MakeShared<double>(0.0);
			const auto StillAsking = [this]()
			{
				ASSERT_THAT(IsTrue(IsOnMap(FarmMap)));
				ASSERT_THAT(IsTrue(IsOpen<UVestigePauseMenuWidget>()));
				ASSERT_THAT(IsTrue(IsShown(TEXT("ConfirmPanel"))));
				ASSERT_THAT(IsTrue(IsClockHeld()));
			};
			TestCommandBuilder.Then(
				[Confirm, Confirmed, StillAsking]()
				{
					*Confirm = PointOn(Choice(TEXT("ConfirmQuitButton")), 0.5, 0.5);
					*Confirmed = FindGameWorld()->GetTimeSeconds();
					SendClick(*Confirm, EKeys::LeftMouseButton);
					SendClick(*Confirm, EKeys::LeftMouseButton);
					for (const FKey& Key : {EKeys::Enter, EKeys::Gamepad_FaceButton_Bottom, EKeys::Escape, EKeys::Gamepad_FaceButton_Right,
							 EKeys::Gamepad_Special_Right})
					{
						SendKey(Key);
					}
					StillAsking();
				});
			// When a real second press comes: a few frames later, still inside the wait.
			WaitUntil(TEXT("part of the wait has passed"),
				[Confirmed]()
				{
					return FindGameWorld()->GetTimeSeconds() >= *Confirmed + 0.08;
				});
			TestCommandBuilder.Then(
				[this, Confirm, Confirmed, StillAsking]()
				{
					ASSERT_THAT(IsTrue(FindGameWorld()->GetTimeSeconds() < *Confirmed + 0.25));
					SendClick(PointOn(Choice(TEXT("KeepPlayingButton")), 0.5, 0.5), EKeys::LeftMouseButton);
					SendKey(EKeys::Escape);
					StillAsking();
				});
			WaitForTheTitle();
			WaitSeconds(0.5);
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsTitleOnContinue()));
				});
		}

		TEST_METHOD(ARefusedQuitToTitleGivesTheMenuBack)
		{
			SeedASaveForTheTitle();
			AskToQuitToTitle(false);
			TestRunner->AddExpectedMessagePlain(
				TEXT("Can't travel while the world is tearing down"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
			ConfirmTheQuestion(false);
			// The farm has no refusal of its own to bring about, so the engine is told the world is closing, which travel refuses.
			TestCommandBuilder.Then(
				[this]()
				{
					bSetTearingDown = true;
					FindGameWorld()->bIsTearingDown = true;
				});
			WaitSeconds(0.6);
			TestCommandBuilder.Then(
				[this]()
				{
					FindGameWorld()->bIsTearingDown = false;
					ASSERT_THAT(IsTrue(IsOnMap(FarmMap)));
					ASSERT_THAT(IsTrue(IsOpen<UVestigePauseMenuWidget>() && IsShown(TEXT("ConfirmPanel"))));
					ASSERT_THAT(IsTrue(IsClockHeld()));
					SendKey(EKeys::Escape);
				});
			WaitForFocus(TEXT("QuitToTitleButton"));
			Press(EKeys::Enter);
			WaitForFocus(TEXT("KeepPlayingButton"));
			ConfirmTheQuestion(false);
			WaitForTheTitle();
		}

		/** A check of what a player sees. It doesn't prove the HUD clears its timer: a destroyed HUD's timer wouldn't fire anyway. */
		TEST_METHOD(AMapThatClosesWhileLeavingOpensNoTitle)
		{
			AskToQuitToTitle(false);
			ConfirmTheQuestion(false);
			const TSharedRef<TWeakObjectPtr<UWorld>> Farm = MakeShared<TWeakObjectPtr<UWorld>>();
			TestCommandBuilder.Then(
				[Farm]()
				{
					*Farm = FindGameWorld();
					UGameplayStatics::OpenLevel(FindGameWorld(), FarmMap);
				});
			WaitUntil(
				TEXT("the farm has opened again"),
				[Farm]()
				{
					return IsOnMap(FarmMap) && FindGameWorld() != Farm->Get();
				},
				SetupTimeout);
			WaitSeconds(1.0);
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(IsOnMap(FarmMap)));
				});
		}
	};
} // namespace VestigePauseMenuInputTests

#endif // WITH_DEV_AUTOMATION_TESTS
