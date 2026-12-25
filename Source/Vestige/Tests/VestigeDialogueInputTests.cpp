// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Characters/VestigeConversationComponent.h"
#include "Characters/VestigeNpcCharacter.h"
#include "Characters/VestigeRelationshipComponent.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeContentCatalog.h"
#include "CQTest.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "Internationalization/Text.h"
#include "Tests/VestigeTestGame.h"
#include "Tests/VestigeTestSlate.h"
#include "UI/VestigeDialogueChoiceButton.h"
#include "UI/VestigeDialogueWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeDialogueInputTests
{
	/** How long the game gets to find Hob, open the box and focus it. */
	const FTimespan SetupTimeout = FTimespan::FromSeconds(15.0);

	/** How long a key gets to do its work. A bug shows as this running out, so it is short. */
	const FTimespan KeyTimeout = FTimespan::FromSeconds(3.0);

	/** Frames to let pass after a key or a click, so a focus change has landed. */
	constexpr int32 SettleFrames = 10;

	/** The reply the tests focus, and the line it leads to. The first reply leads elsewhere, so a lost focus shows. */
	constexpr int32 FocusedReply = 1;
	const TCHAR* const FocusedReplyAnswer = TEXT("Hob.Meet.Answer.Name");

	using VestigeTestGame::FindGameWorld;

	APlayerController* FindController()
	{
		const UWorld* World = FindGameWorld();
		return World ? World->GetFirstPlayerController() : nullptr;
	}

	AVestigeNpcCharacter* FindAnNpc()
	{
		if (UWorld* World = FindGameWorld())
		{
			for (TActorIterator<AVestigeNpcCharacter> It(World); It; ++It)
			{
				return *It;
			}
		}
		return nullptr;
	}

	UVestigeConversationComponent* FindTalk()
	{
		const APlayerController* Controller = FindController();
		return Controller ? UVestigeConversationComponent::Find(Controller->PlayerState.Get()) : nullptr;
	}

	/** The box the HUD made in the game, or none before the first talk. */
	UVestigeDialogueWidget* FindBox()
	{
		const UWorld* World = FindGameWorld();
		for (TObjectIterator<UVestigeDialogueWidget> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World)
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** The key of the line the talk is on, or an empty string with no talk. */
	FString LineKey()
	{
		const UVestigeConversationComponent* Talk = FindTalk();
		FName TableId;
		FString Key;
		if (Talk && Talk->IsInConversation() && FTextInspector::GetTableIdAndKey(Talk->GetLineText(), TableId, Key))
		{
			return Key;
		}
		return FString();
	}

	/** Whether user 0's Slate focus is on Widget or inside it. */
	bool IsFocused(const UWidget* Widget)
	{
		const int32 User = VestigeTestSlate::FindUserIndex();
		const TSharedPtr<SWidget> Cached = Widget ? Widget->GetCachedWidget() : nullptr;
		return User != INDEX_NONE && Cached
			&& (FSlateApplication::Get().GetUserFocusedWidget(User) == Cached
				|| FSlateApplication::Get().HasUserFocusedDescendants(Cached.ToSharedRef(), User));
	}

	/** The index of the reply with the focus, or INDEX_NONE. */
	int32 FindFocusedReply()
	{
		const UVestigeDialogueWidget* Box = FindBox();
		for (int32 Index = 0; Box && Index < Box->GetChoiceButtonsForTests().Num(); ++Index)
		{
			if (Box->IsReplyShownForTests(Index) && IsFocused(Box->GetChoiceButtonsForTests()[Index]))
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	/** Keys sent to the dialogue box in the running game. Runs only in an off-screen game (Tools/Verify-Vestige.ps1 -Game). */
	TEST_CLASS_WITH_FLAGS(DialogueInput, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		int32 FramesWaited = 0;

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

		/** Ends an earlier method's talk, forgets Hob and starts the first meeting, whose first line is typing. */
		void StartTheMeeting()
		{
			TestCommandBuilder
				.Until(
					TEXT("Hob and the player are in the game"),
					[]()
					{
						return FindTalk() != nullptr && FindAnNpc() != nullptr;
					},
					SetupTimeout)
				.Then(
					[]()
					{
						FindTalk()->EndConversation();
					})
				.Until(
					TEXT("the box is closed"),
					[]()
					{
						return !FindBox() || !FindBox()->IsActivated();
					},
					SetupTimeout);
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					// The keyboard first: a change of input type asks for the desired focus again.
					VestigeTestSlate::SendKey(EKeys::LeftShift);
					UVestigeRelationshipComponent* Relationships = UVestigeRelationshipComponent::Find(FindController()->PlayerState.Get());
					ASSERT_THAT(IsNotNull(Relationships));
					Relationships->StartNewGame();
					const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(FindGameWorld());
					const UVestigeCharacterData* Hob =
						Catalog->Find<UVestigeCharacterData>(FPrimaryAssetId(UVestigeCharacterData::AssetType, TEXT("Base.Hob")));
					ASSERT_THAT(IsNotNull(Hob));
					ASSERT_THAT(IsTrue(FindTalk()->StartConversation(*FindAnNpc(), *Hob)));
				});
			TestCommandBuilder.Until(
				TEXT("the box is open and has the focus"),
				[]()
				{
					return FindBox() && FindBox()->IsActivated() && IsFocused(FindBox()) && LineKey() == TEXT("Hob.Meet.010");
				},
				SetupTimeout);
		}

		/** The meeting's line with three replies, with the second one focused by Down. */
		void FocusTheSecondReply()
		{
			StartTheMeeting();
			// Finishes the first line, goes on, finishes the second: its replies show.
			for (int32 Press = 0; Press < 3; ++Press)
			{
				TestCommandBuilder.Then(
					[]()
					{
						VestigeTestSlate::SendKey(EKeys::F);
					});
				WaitFrames();
			}
			TestCommandBuilder.Until(
				TEXT("the first reply has the focus"),
				[]()
				{
					return LineKey() == TEXT("Hob.Meet.020") && FindFocusedReply() == 0;
				},
				KeyTimeout);
			TestCommandBuilder.Then(
				[]()
				{
					VestigeTestSlate::SendKey(EKeys::Down);
				});
			TestCommandBuilder.Until(
				TEXT("the second reply has the focus"),
				[]()
				{
					return FindFocusedReply() == FocusedReply;
				},
				KeyTimeout);
			WaitFrames();
		}

		TEST_METHOD(NextPicksTheFocusedReply)
		{
			FocusTheSecondReply();
			TestCommandBuilder.Then(
				[]()
				{
					VestigeTestSlate::SendKey(EKeys::F);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					const FString Evidence = FString::Printf(TEXT("reply 1 focused; F led to %s"), *LineKey());
					ASSERT_THAT(IsTrue(LineKey() == FocusedReplyAnswer, *Evidence));
				});
		}
	};
} // namespace VestigeDialogueInputTests

#endif // WITH_DEV_AUTOMATION_TESTS
