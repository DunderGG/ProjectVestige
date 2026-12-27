// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CommonActivatableWidget.h"
#include "CQTest.h"
#include "Framework/Application/NavigationConfig.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "UI/VestigeNavigationConfig.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeNavigationTests
{
	const TCHAR* const BagWidgetPath = TEXT("/Game/Vestige/UI/WBP_Bag.WBP_Bag_C");
	const TCHAR* const DialogueWidgetPath = TEXT("/Game/Vestige/UI/WBP_Dialogue.WBP_Dialogue_C");
	const TCHAR* const SettingsWidgetPath = TEXT("/Game/Vestige/UI/WBP_Settings.WBP_Settings_C");
	const TCHAR* const PauseMenuWidgetPath = TEXT("/Game/Vestige/UI/WBP_PauseMenu.WBP_PauseMenu_C");
	const TCHAR* const MenuContextPath = TEXT("/Game/Vestige/Input/IMC_Menu.IMC_Menu");

	FKeyEvent MakeKeyEvent(const FKey& Key, bool bShift = false)
	{
		return FKeyEvent(Key, FModifierKeysState(bShift, false, false, false, false, false, false, false, false), 0, false, 0, 0);
	}

	/** The mapping context of a screen class, as its Blueprint's defaults set it (Common UI's InputMapping). */
	const UInputMappingContext* FindScreenContext(const TCHAR* ClassPath)
	{
		const UClass* ScreenClass = LoadClass<UCommonActivatableWidget>(nullptr, ClassPath);
		const FObjectProperty* Property = FindFProperty<FObjectProperty>(UCommonActivatableWidget::StaticClass(), TEXT("InputMapping"));
		if (!ScreenClass || !Property)
		{
			return nullptr;
		}
		return Cast<UInputMappingContext>(Property->GetObjectPropertyValue_InContainer(ScreenClass->GetDefaultObject()));
	}

	/** The game's Slate navigation config: Tab is a game key, the rest of the engine's defaults stay. */
	TEST_CLASS(NavigationConfig, "Vestige")
	{
		TEST_METHOD(TabDoesNotMoveTheFocus)
		{
			const auto Config = VestigeUI::MakeNavigationConfig();

			ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(EKeys::Tab)) == EUINavigation::Invalid));
			ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(EKeys::Tab, true)) == EUINavigation::Invalid));
			// Everything else a player moves the focus with is still there.
			ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(EKeys::Left)) == EUINavigation::Left));
			ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(EKeys::Right)) == EUINavigation::Right));
			ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(EKeys::Up)) == EUINavigation::Up));
			ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(EKeys::Down)) == EUINavigation::Down));
			ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(EKeys::Gamepad_DPad_Left)) == EUINavigation::Left));
			ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(EKeys::Gamepad_DPad_Right)) == EUINavigation::Right));
			ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(EKeys::Gamepad_DPad_Up)) == EUINavigation::Up));
			ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(EKeys::Gamepad_DPad_Down)) == EUINavigation::Down));
			ASSERT_THAT(IsTrue(Config->GetNavigationActionFromKey(MakeKeyEvent(EKeys::Enter)) == EUINavigationAction::Accept));
			ASSERT_THAT(IsTrue(Config->GetNavigationActionFromKey(MakeKeyEvent(EKeys::SpaceBar)) == EUINavigationAction::Accept));
			ASSERT_THAT(IsTrue(Config->GetNavigationActionFromKey(MakeKeyEvent(EKeys::Virtual_Gamepad_Accept.GetVirtualKey()))
				== EUINavigationAction::Accept));
		}

		TEST_METHOD(ScreenKeysAreNotNavigationKeys)
		{
			const auto Config = VestigeUI::MakeNavigationConfig();

			for (const TCHAR* Path : {BagWidgetPath, DialogueWidgetPath, SettingsWidgetPath, PauseMenuWidgetPath})
			{
				const UInputMappingContext* Context = FindScreenContext(Path);
				ASSERT_THAT(IsNotNull(Context));
				for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
				{
					// A key that moves the focus is taken by the focused button before the screen's action sees it.
					ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(Mapping.Key)) == EUINavigation::Invalid));
				}
			}

			// The menu key's own context is in force during play, so it must not take a navigation key either.
			const UInputMappingContext* MenuContext = LoadObject<UInputMappingContext>(nullptr, MenuContextPath);
			ASSERT_THAT(IsNotNull(MenuContext));
			for (const FEnhancedActionKeyMapping& Mapping : MenuContext->GetMappings())
			{
				ASSERT_THAT(IsTrue(Config->GetNavigationDirectionFromKey(MakeKeyEvent(Mapping.Key)) == EUINavigation::Invalid));
			}
		}
	};
} // namespace VestigeNavigationTests

#endif // WITH_DEV_AUTOMATION_TESTS
