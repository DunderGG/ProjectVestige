// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "CQTest.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeHudSettings.h"
#include "UObject/UnrealType.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeHudSettingsTests
{
	/** The settings are tuning, so these check the limits and where the HUD reads them, never their values. */
	TEST_CLASS(HudSettings, "Vestige")
	{
		FActorTestSpawner Spawner;

		TEST_METHOD(TheMessageCapStaysInItsRange)
		{
			ASSERT_THAT(IsTrue(UVestigeHudSettings::ClampMaxMessages(0) == VestigeHudLimits::FewestMessages));
			ASSERT_THAT(IsTrue(UVestigeHudSettings::ClampMaxMessages(5) == 5));
			ASSERT_THAT(
				IsTrue(UVestigeHudSettings::ClampMaxMessages(VestigeHudLimits::MostMessages + 1) == VestigeHudLimits::MostMessages));
		}

		TEST_METHOD(TheProjectSettingsAreInRange)
		{
			const UVestigeHudSettings& Settings = UVestigeHudSettings::Get();

			ASSERT_THAT(IsTrue(Settings.GetMaxMessages() >= VestigeHudLimits::FewestMessages));
			ASSERT_THAT(IsTrue(Settings.GetMaxMessages() <= VestigeHudLimits::MostMessages));
			ASSERT_THAT(IsTrue(Settings.GetMessageSeconds(0) >= VestigeHudLimits::ShortestMessageSeconds));
			ASSERT_THAT(IsTrue(Settings.GetMessageSeconds(60) > Settings.GetMessageSeconds(10)));
		}

		/** Sets one of a settings object's private times, so the rule is tested apart from the tuning. */
		static void SetTime(UVestigeHudSettings& Settings, const TCHAR* Property, float Seconds)
		{
			const FFloatProperty* Found = FindFProperty<FFloatProperty>(UVestigeHudSettings::StaticClass(), Property);
			check(Found);
			Found->SetPropertyValue_InContainer(&Settings, Seconds);
		}

		TEST_METHOD(AMessagesTimeGrowsWithItsCharactersBetweenTheShortestAndTheLongest)
		{
			UVestigeHudSettings& Settings = *NewObject<UVestigeHudSettings>();
			SetTime(Settings, TEXT("MessageBaseSeconds"), 1.f);
			SetTime(Settings, TEXT("MessageSecondsPerCharacter"), 0.5f);
			SetTime(Settings, TEXT("MinMessageSeconds"), 3.f);
			SetTime(Settings, TEXT("MaxMessageSeconds"), 8.f);

			ASSERT_THAT(IsTrue(Settings.GetMessageSeconds(0) == 3.f));
			ASSERT_THAT(IsTrue(Settings.GetMessageSeconds(4) == 3.f));
			ASSERT_THAT(IsTrue(Settings.GetMessageSeconds(5) == 3.5f));
			ASSERT_THAT(IsTrue(Settings.GetMessageSeconds(13) == 7.5f));
			ASSERT_THAT(IsTrue(Settings.GetMessageSeconds(14) == 8.f));
			ASSERT_THAT(IsTrue(Settings.GetMessageSeconds(500) == 8.f));
		}

		TEST_METHOD(TheHudTakesItsMessageCapFromTheSettings)
		{
			AVestigeHUD& Hud = Spawner.SpawnActor<AVestigeHUD>();
			Hud.DispatchBeginPlay();

			ASSERT_THAT(IsTrue(Hud.GetMaxMessages() == UVestigeHudSettings::Get().GetMaxMessages()));
		}
	};
}

#endif
