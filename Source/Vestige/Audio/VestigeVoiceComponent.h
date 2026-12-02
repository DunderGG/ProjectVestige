// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Audio/VestigeVoiceLibrary.h"
#include "Components/ActorComponent.h"
#include "VestigeVoiceComponent.generated.h"

class UAudioComponent;
class USoundBase;
class UVestigeConversationComponent;
struct FStreamableHandle;

namespace VestigeVoice
{
	/** How long a voice fades out when its line ends, so a cut isn't a click. */
	inline constexpr float FadeOutSeconds = 0.1f;
}

/**
 * Plays the voice of the line the player's conversation component shows (Systems.md, section 28): a talk's line flat, a passing line
 * at its speaker. It listens to the conversation component's events and knows no rule; the conversation component knows nothing of
 * voices. One voice at a time, from one audio component, so a new clip replaces the one before. A text with no clip, or a clip
 * not yet loaded, is silent: the text is the line. Created by the HUD, which hands it the conversation component. Not saved.
 */
UCLASS(ClassGroup = (Audio))
class UVestigeVoiceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/**
	 * Starts following Conversation: builds the library from the catalogue's voice sets and loads their clips asynchronously. A second
	 * call first stops following the first conversation, so the component never listens twice.
	 */
	void Follow(UVestigeConversationComponent& Conversation);

	/** The sound started for the current line, or nullptr when none plays: no clip, a line that ended or a stop. */
	const USoundBase* GetPlayingSound() const { return PlayingSound; }

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only: the audio component the voice plays through, or nullptr before the first clip starts. */
	UAudioComponent* GetAudioComponentForTests() const { return VoiceAudio; }

	/** For tests only: whether this component follows Followed, the conversation component it was handed. */
	bool IsFollowingForTests(const UVestigeConversationComponent& Followed) const { return Conversation.Get() == &Followed; }

	/** For tests only: the clips' load, or nullptr when none was asked for. */
	TSharedPtr<FStreamableHandle> GetLoadHandleForTests() const { return LoadHandle; }
#endif

protected:
	/** Stops following, stops the voice and cancels the load. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Unbinds from the followed conversation, cancels the load and stops the voice. */
	void StopFollowing();

	/** Bound to OnLineChanged: starts the clip of the shown text flat, or stops the voice when it has none. */
	void HandleLineChanged();

	/** Bound to OnConversationEnded and OnPassingLineEnded: fades the voice out. */
	void HandleLineEnded();

	/** Bound to OnPassingLineStarted: starts the clip of the caption's text at its speaker. */
	void HandlePassingLineStarted();

	/** Starts the clip of Text, flat or at Speaker's location. Stops the voice when Text has no clip or it isn't loaded. */
	void PlayVoiceOf(const FText& Text, const AActor* Speaker);

	/** Fades the voice out and forgets the sound. */
	void FadeOutVoice();

	/** The audio component the voice plays through, made on first use. */
	UAudioComponent& GetOrMakeVoiceAudio();

	/** Warns about each clip that didn't load. The completion of the load, bound weakly. */
	void FinishLoading();

	TWeakObjectPtr<UVestigeConversationComponent> Conversation;

	FVestigeVoiceLibrary Library;

	/** Keeps the clips in memory until EndPlay. Cancelled there, so a late completion never reaches a dead component. */
	TSharedPtr<FStreamableHandle> LoadHandle;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> VoiceAudio;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> PlayingSound;
};
