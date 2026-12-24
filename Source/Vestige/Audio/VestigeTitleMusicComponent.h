// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "VestigeTitleMusicComponent.generated.h"

class UAudioComponent;
class USoundWave;

/**
 * Plays the title's looping theme (Systems.md, section 14): one 2D voice, faded in when asked, faded out when asked and stopped with
 * the map. It has no volume of its own and doesn't know when the farm opens: the title HUD that owns it decides that. Without a theme
 * it is silent.
 */
UCLASS(ClassGroup = (Audio))
class UVestigeTitleMusicComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UVestigeTitleMusicComponent();

	/** Fades the theme in from its start. Does nothing while it already plays, unless it is fading out. */
	void Play();

	/** Fades the theme out over Seconds. True if it was playing, even at a volume of 0, so there is a fade to wait for. */
	bool FadeOut(float Seconds);

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only: the audio component the theme plays through, or nullptr before it first plays. */
	UAudioComponent* GetAudioComponentForTests() const { return ThemeAudio; }
#endif

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Whether the theme is playing and not on its way out. */
	bool IsThemePlaying() const;

	/** The audio component the theme plays through, made on first use. */
	UAudioComponent& GetOrMakeThemeAudio();

	/** The theme, a looping wave in SCL_Music. */
	UPROPERTY(EditDefaultsOnly, Category = "Music", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundWave> Theme;

	/** Seconds the theme takes to reach full volume when it starts. */
	UPROPERTY(EditDefaultsOnly, Category = "Music", meta = (AllowPrivateAccess = "true", ClampMin = "0", Units = "s"))
	float FadeInSeconds = 2.f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ThemeAudio;
};
