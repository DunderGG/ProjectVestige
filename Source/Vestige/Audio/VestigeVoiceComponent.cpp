// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Audio/VestigeVoiceComponent.h"

#include "Audio/VestigeAudioLog.h"
#include "Characters/VestigeConversationComponent.h"
#include "Components/AudioComponent.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeVoiceData.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundBase.h"

void UVestigeVoiceComponent::Follow(UVestigeConversationComponent& InConversation)
{
	StopFollowing();

	Conversation = &InConversation;
	InConversation.OnLineChanged.AddUObject(this, &UVestigeVoiceComponent::HandleLineChanged);
	InConversation.OnConversationEnded.AddUObject(this, &UVestigeVoiceComponent::HandleLineEnded);
	InConversation.OnPassingLineStarted.AddUObject(this, &UVestigeVoiceComponent::HandlePassingLineStarted);
	InConversation.OnPassingLineEnded.AddUObject(this, &UVestigeVoiceComponent::HandleLineEnded);

	TArray<const UVestigeVoiceData*> Sets;
	if (const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(GetWorld()))
	{
		TArray<const UVestigeContentData*> Content;
		Catalog->FindAll(UVestigeVoiceData::AssetType, Content);
		for (const UVestigeContentData* Data : Content)
		{
			Sets.Add(Cast<UVestigeVoiceData>(Data));
		}
	}
	Library.Build(Sets);

	// RequestAsyncLoad of no paths logs and never calls back, so nothing is asked for and no handle is kept.
	TArray<FSoftObjectPath> Paths;
	Library.GetSoundPaths(Paths);
	if (Paths.IsEmpty())
	{
		return;
	}
	LoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		MoveTemp(Paths), FStreamableDelegate::CreateWeakLambda(this,
							 [this]()
							 {
								 FinishLoading();
							 }));
}

void UVestigeVoiceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopFollowing();
	if (VoiceAudio)
	{
		VoiceAudio->DestroyComponent();
		VoiceAudio = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UVestigeVoiceComponent::StopFollowing()
{
	if (UVestigeConversationComponent* Followed = Conversation.Get())
	{
		Followed->OnLineChanged.RemoveAll(this);
		Followed->OnConversationEnded.RemoveAll(this);
		Followed->OnPassingLineStarted.RemoveAll(this);
		Followed->OnPassingLineEnded.RemoveAll(this);
	}
	Conversation.Reset();

	// Cancelled, never released: a released handle still runs its completion when the load ends.
	if (LoadHandle.IsValid())
	{
		LoadHandle->CancelHandle();
	}
	LoadHandle.Reset();
	Library.Reset();

	if (VoiceAudio)
	{
		VoiceAudio->Stop();
	}
	PlayingSound = nullptr;
}

void UVestigeVoiceComponent::HandleLineChanged()
{
	const UVestigeConversationComponent* Followed = Conversation.Get();
	if (!Followed)
	{
		return;
	}
	PlayVoiceOf(Followed->GetLineText(), nullptr);
}

void UVestigeVoiceComponent::HandleLineEnded()
{
	FadeOutVoice();
}

void UVestigeVoiceComponent::HandlePassingLineStarted()
{
	const UVestigeConversationComponent* Followed = Conversation.Get();
	if (!Followed)
	{
		return;
	}
	PlayVoiceOf(Followed->GetPassingLineText(), Followed->GetPassingSpeakerActor());
}

void UVestigeVoiceComponent::PlayVoiceOf(const FText& Text, const AActor* Speaker)
{
	const TSoftObjectPtr<USoundBase>* Clip = Library.Find(Text);
	if (!Clip)
	{
		VESTIGE_LOG(this, LogVestigeAudio, Verbose, "No voice for {Key}.", FTextInspector::GetKey(Text).Get(FString()));
		FadeOutVoice();
		return;
	}
	USoundBase* Sound = Clip->Get();
	if (!Sound)
	{
		VESTIGE_LOG(this, LogVestigeAudio, Verbose, "The voice for {Key} isn't loaded yet.", FTextInspector::GetKey(Text).Get(FString()));
		FadeOutVoice();
		return;
	}

	// Stop first: SetSound on a playing component restarts it by itself, so Play after it would start the clip twice.
	UAudioComponent& Audio = GetOrMakeVoiceAudio();
	Audio.Stop();
	Audio.bAllowSpatialization = Speaker != nullptr;
	if (Speaker)
	{
		Audio.SetWorldLocation(Speaker->GetActorLocation());
	}
	Audio.SetSound(Sound);
	Audio.Play();
	PlayingSound = Sound;
	VESTIGE_LOG(
		this, LogVestigeAudio, Verbose, "Playing {Sound} for {Key}.", Sound->GetName(), FTextInspector::GetKey(Text).Get(FString()));
}

void UVestigeVoiceComponent::FadeOutVoice()
{
	if (VoiceAudio && VoiceAudio->IsPlaying())
	{
		VoiceAudio->FadeOut(VestigeVoice::FadeOutSeconds, 0.f);
	}
	PlayingSound = nullptr;
}

UAudioComponent& UVestigeVoiceComponent::GetOrMakeVoiceAudio()
{
	if (!VoiceAudio)
	{
		VoiceAudio = NewObject<UAudioComponent>(GetOwner());
		VoiceAudio->bAutoActivate = false;
		VoiceAudio->bIsUISound = false;
		VoiceAudio->bAutoDestroy = false;
		VoiceAudio->RegisterComponent();
	}
	return *VoiceAudio;
}

void UVestigeVoiceComponent::FinishLoading()
{
	TArray<FSoftObjectPath> Paths;
	Library.GetSoundPaths(Paths);
	for (const FSoftObjectPath& Path : Paths)
	{
		if (!Path.ResolveObject())
		{
			VESTIGE_LOG(this, LogVestigeAudio, Warning, "The voice clip {Path} didn't load, so its line is silent.", Path.ToString());
		}
	}
}
