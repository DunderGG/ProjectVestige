// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeTitleMusicComponent.h"

#include "Audio/VestigeAudioLog.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundWave.h"

namespace VestigeTitleMusic
{
	// A soft S-shaped ramp hides the entrance and exit better than a straight line, as for the farm's music.
	constexpr EAudioFaderCurve FadeCurve = EAudioFaderCurve::SCurve;
}

UVestigeTitleMusicComponent::UVestigeTitleMusicComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UVestigeTitleMusicComponent::Play()
{
	if (!Theme || IsThemePlaying())
	{
		return;
	}
	UAudioComponent& Audio = GetOrMakeThemeAudio();
	// Stop first: SetSound on a playing component restarts it by itself, without the fade.
	Audio.Stop();
	Audio.SetSound(Theme);
	Audio.FadeIn(FadeInSeconds, 1.f, 0.f, VestigeTitleMusic::FadeCurve);
	VESTIGE_LOG(this, LogVestigeAudio, Verbose, "Started the title theme {Sound}.", Theme->GetName());
}

bool UVestigeTitleMusicComponent::FadeOut(float Seconds)
{
	if (!IsThemePlaying())
	{
		return false;
	}
	// The component stops itself when the fade ends.
	ThemeAudio->FadeOut(Seconds, 0.f, VestigeTitleMusic::FadeCurve);
	return true;
}

void UVestigeTitleMusicComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ThemeAudio)
	{
		ThemeAudio->DestroyComponent();
		ThemeAudio = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

bool UVestigeTitleMusicComponent::IsThemePlaying() const
{
	return ThemeAudio && ThemeAudio->IsPlaying() && ThemeAudio->GetPlayState() != EAudioComponentPlayState::FadingOut;
}

UAudioComponent& UVestigeTitleMusicComponent::GetOrMakeThemeAudio()
{
	if (!ThemeAudio)
	{
		ThemeAudio = NewObject<UAudioComponent>(GetOwner());
		ThemeAudio->bAutoActivate = false;
		ThemeAudio->bAutoDestroy = false;
		ThemeAudio->bAllowSpatialization = false;
		ThemeAudio->bIsUISound = false;
		ThemeAudio->RegisterComponent();
	}
	return *ThemeAudio;
}
