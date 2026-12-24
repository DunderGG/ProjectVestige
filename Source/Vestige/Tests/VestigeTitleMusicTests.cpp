// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/VestigeTitleMusicComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Components/AudioComponent.h"
#include "CQTest.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundWave.h"
#include "UI/VestigeTitleHUD.h"
#include "UObject/UnrealType.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeTitleMusicTests
{
	const TCHAR* const ThemePath = TEXT("/Game/Vestige/Audio/Music/S_Music_Title.S_Music_Title");
	const TCHAR* const MusicClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_Music.SCL_Music");
	const TCHAR* const TitleHudPath = TEXT("/Game/Vestige/Blueprints/BP_TitleHUD.BP_TitleHUD_C");
	constexpr float FadeSeconds = 0.2f;

	TEST_CLASS(TitleMusic, "Vestige")
	{
		FActorTestSpawner Spawner;

		static const FObjectProperty* ThemeProperty()
		{
			return FindFProperty<FObjectProperty>(UVestigeTitleMusicComponent::StaticClass(), TEXT("Theme"));
		}

		/** A music component on an actor that has begun play, as on the title HUD. */
		UVestigeTitleMusicComponent& MakePlayer(AActor& Owner)
		{
			if (!Owner.HasActorBegunPlay())
			{
				Owner.DispatchBeginPlay();
			}
			UVestigeTitleMusicComponent* Player = NewObject<UVestigeTitleMusicComponent>(&Owner);
			Player->RegisterComponent();
			return *Player;
		}

		TEST_METHOD(TheThemeLoopsAndKeepsItsPlaceWhenSilent)
		{
			const USoundWave* Theme = LoadObject<USoundWave>(nullptr, ThemePath);
			ASSERT_THAT(IsNotNull(Theme));
			const USoundClass* Music = LoadObject<USoundClass>(nullptr, MusicClassPath);
			ASSERT_THAT(IsNotNull(Music));
			ASSERT_THAT(IsTrue(Theme->SoundClassObject == Music));
			ASSERT_THAT(IsTrue(Theme->NumChannels == 2));
			ASSERT_THAT(IsTrue(Theme->bLooping));
			// With the default, raising Music from 0 could start the theme over.
			ASSERT_THAT(IsTrue(Theme->VirtualizationMode == EVirtualizationMode::PlayWhenSilent));
			ASSERT_THAT(IsTrue(Theme->LoadingBehavior == ESoundWaveLoadingBehavior::PrimeOnLoad));
			ASSERT_THAT(IsNull(Theme->AttenuationSettings.Get()));
			// PCM, unlike other music: the project's codec dropped the first milliseconds of every pass, a fault at each loop
			// (recorded 2026-12-24). The wave's own setting, not the project default it would resolve to.
			ASSERT_THAT(IsTrue(Theme->GetSoundAssetCompressionTypeEnum() == ESoundAssetCompressionType::PCM));
		}

		TEST_METHOD(TheTitleHasOneThemePlayer)
		{
			UClass* HudClass = LoadClass<AVestigeTitleHUD>(nullptr, TitleHudPath);
			ASSERT_THAT(IsNotNull(HudClass));
			TArray<UVestigeTitleMusicComponent*> Players;
			GetDefault<AActor>(HudClass)->GetComponents(Players);
			ASSERT_THAT(IsTrue(Players.Num() == 1));
			ASSERT_THAT(IsNotNull(ThemeProperty()));
			const UObject* Theme = ThemeProperty()->GetObjectPropertyValue_InContainer(Players[0]);
			ASSERT_THAT(IsNotNull(Theme));
			ASSERT_THAT(AreEqual(Theme->GetPathName(), FString(ThemePath)));
		}

		TEST_METHOD(WithoutAThemeNothingPlaysAndLeavingDoesNotWait)
		{
			UVestigeTitleMusicComponent& Player = MakePlayer(Spawner.SpawnActor<AActor>());
			Player.Play();
			ASSERT_THAT(IsNull(Player.GetAudioComponentForTests()));
			// False means the HUD has no fade to wait for.
			ASSERT_THAT(IsFalse(Player.FadeOut(FadeSeconds)));
		}

		TEST_METHOD(TheThemePlaysOnOneVoiceAndFadesOutOnce)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			UVestigeTitleMusicComponent& Player = MakePlayer(Owner);
			USoundWave* Theme = LoadObject<USoundWave>(nullptr, ThemePath);
			ASSERT_THAT(IsNotNull(Theme));
			ASSERT_THAT(IsNotNull(ThemeProperty()));
			ThemeProperty()->SetObjectPropertyValue_InContainer(&Player, Theme);
			// Without a device the engine plays nothing, and this test would prove nothing.
			ASSERT_THAT(IsTrue(Spawner.GetWorld().GetAudioDevice().IsValid(), TEXT("the test world has no audio device")));

			ASSERT_THAT(IsFalse(Player.FadeOut(FadeSeconds)));
			Player.Play();
			UAudioComponent* Voice = Player.GetAudioComponentForTests();
			ASSERT_THAT(IsNotNull(Voice));
			ASSERT_THAT(IsTrue(Voice->IsPlaying()));
			Player.Play();
			ASSERT_THAT(IsTrue(Player.GetAudioComponentForTests() == Voice));

			ASSERT_THAT(IsTrue(Player.FadeOut(FadeSeconds)));
			ASSERT_THAT(IsFalse(Player.FadeOut(FadeSeconds)));
			// A failed start brings the theme back during the fade.
			Player.Play();
			ASSERT_THAT(IsTrue(Player.GetAudioComponentForTests() == Voice));
			ASSERT_THAT(IsTrue(Voice->IsPlaying() && Voice->GetPlayState() != EAudioComponentPlayState::FadingOut));

			const TWeakObjectPtr<UAudioComponent> Left = Voice;
			Owner.Destroy();
			ASSERT_THAT(IsFalse(Left.IsValid() && Left->IsPlaying()));
		}
	};
} // namespace VestigeTitleMusicTests

#endif // WITH_DEV_AUTOMATION_TESTS
