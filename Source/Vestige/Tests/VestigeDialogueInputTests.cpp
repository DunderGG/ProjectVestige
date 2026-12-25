// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Characters/VestigeConversationComponent.h"
#include "Characters/VestigeNpcCharacter.h"
#include "Characters/VestigeRelationshipComponent.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeContentCatalog.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "Input/CommonUIActionRouterBase.h"
#include "Internationalization/Text.h"
#include "Tests/VestigeTestGame.h"
#include "Tests/VestigeTestSlate.h"
#include "UI/VestigeBagWidget.h"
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

	/** The speaker's name: a point of the box where no reply is. */
	FVector2D PointOnTheBox()
	{
		return VestigeTestSlate::PointOn(FindBox()->GetWidgetFromName(TEXT("SpeakerNameText")), 0.5, 0.5);
	}

	/** Whether the game has the input again: Common UI's input mode is Game and the focus is on the viewport. */
	bool IsBackInTheGame()
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		const UCommonUIActionRouterBase* Router = LocalPlayer ? LocalPlayer->GetSubsystem<UCommonUIActionRouterBase>() : nullptr;
		const int32 User = VestigeTestSlate::FindUserIndex();
		return Router && User != INDEX_NONE && GEngine->GameViewport && Router->GetActiveInputMode() == ECommonInputMode::Game
			&& FSlateApplication::Get().GetUserFocusedWidget(User) == GEngine->GameViewport->GetGameViewportWidget();
	}

	/** Whether the bag, which only the farmer's own key opens here, is open. */
	bool IsBagOpen()
	{
		const UWorld* World = FindGameWorld();
		for (TObjectIterator<UVestigeBagWidget> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World && It->IsActivated())
			{
				return true;
			}
		}
		return false;
	}

	/** High on the screen, away from the box. */
	FVector2D PointOutsideTheBox()
	{
		return VestigeTestSlate::PointOn(FindBox(), 0.5, 0.15);
	}

	/** Mouse clicks and keys sent to the dialogue box in the running game. Runs only in an off-screen game (Tools/Verify-Vestige.ps1 -Game). */
	TEST_CLASS_WITH_FLAGS(DialogueInput, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		int32 FramesWaited = 0;

		/** What a click left behind, read after the frames that follow it. */
		int32 ReplyAfterClick = INDEX_NONE;
		int32 ReplyAfterArrow = INDEX_NONE;
		FString LineAfterClick;
		FString FocusAfterClick;
		bool bTypingAfterClick = false;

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

		void Click(TFunction<FVector2D()> Point, FKey MouseButton)
		{
			TestCommandBuilder.Then(
				[Point, MouseButton]()
				{
					const FVector2D Position = Point();
					VestigeTestSlate::SendClick(Position, MouseButton);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ReplyAfterClick = FindFocusedReply();
					LineAfterClick = LineKey();
					FocusAfterClick = VestigeTestSlate::DescribeFocus();
					bTypingAfterClick = FindBox()->IsTyping();
				});
		}

		/** A click that no reply takes: the second reply keeps the focus, nothing is chosen, Down moves on and Next picks it. */
		void ExpectAClickToKeepTheReply(TFunction<FVector2D()> Point, FKey MouseButton)
		{
			FocusTheSecondReply();
			Click(Point, MouseButton);
			TestCommandBuilder.Then(
				[]()
				{
					VestigeTestSlate::SendKey(EKeys::Down);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ReplyAfterArrow = FindFocusedReply();
					// Back to the second reply for Next, wherever Down went; with the focus lost, Up does nothing.
					VestigeTestSlate::SendKey(EKeys::Up);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					VestigeTestSlate::SendKey(EKeys::F);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					const FString Evidence = FString::Printf(
						TEXT("reply 1 focused; after the click reply %d, line %s, widget %s; after Down reply %d; Up then F led to %s"),
						ReplyAfterClick, *LineAfterClick, *FocusAfterClick, ReplyAfterArrow, *LineKey());
					ASSERT_THAT(IsTrue(LineAfterClick == TEXT("Hob.Meet.020"), *Evidence));
					ASSERT_THAT(IsTrue(ReplyAfterClick == FocusedReply, *Evidence));
					ASSERT_THAT(IsTrue(ReplyAfterArrow == FocusedReply + 1, *Evidence));
					ASSERT_THAT(IsTrue(LineKey() == FocusedReplyAnswer, *Evidence));
				});
		}

		/** A click that isn't Next, while the first line types: the line stays, and Next still finishes it and then goes on. */
		void ExpectNextToWorkAfterAClick(TFunction<FVector2D()> Point, FKey MouseButton)
		{
			StartTheMeeting();
			Click(Point, MouseButton);
			TestCommandBuilder.Then(
				[]()
				{
					VestigeTestSlate::SendKey(EKeys::F);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					// Finishes the line if it was still typing above; goes on either way once the box has its keys.
					VestigeTestSlate::SendKey(EKeys::F);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					const FString Evidence = FString::Printf(TEXT("after the click line %s, typing %d, widget %s; after F, F line %s"),
						*LineAfterClick, bTypingAfterClick ? 1 : 0, *FocusAfterClick, *LineKey());
					ASSERT_THAT(IsTrue(LineAfterClick == TEXT("Hob.Meet.010"), *Evidence));
					ASSERT_THAT(IsTrue(LineKey() == TEXT("Hob.Meet.020"), *Evidence));
				});
		}

		// No click: the key alone, with the second reply focused.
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
					const FString Evidence = FString::Printf(TEXT("reply 1 focused, no click; F led to %s"), *LineKey());
					ASSERT_THAT(IsTrue(LineKey() == FocusedReplyAnswer, *Evidence));
				});
		}

		TEST_METHOD(ALeftClickOnTheBoxKeepsTheRepliesFocus) { ExpectAClickToKeepTheReply(&PointOnTheBox, EKeys::LeftMouseButton); }

		TEST_METHOD(ARightClickOutsideTheBoxKeepsTheRepliesFocus)
		{
			ExpectAClickToKeepTheReply(&PointOutsideTheBox, EKeys::RightMouseButton);
		}

		TEST_METHOD(ALeftClickOnTheBoxGoesOnAndNextStillWorks)
		{
			StartTheMeeting();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(FindBox()->IsTyping()));
				});
			Click(&PointOnTheBox, EKeys::LeftMouseButton);
			TestCommandBuilder.Then(
				[this]()
				{
					const FString Evidence = FString::Printf(
						TEXT("first click: line %s, typing %d, widget %s"), *LineAfterClick, bTypingAfterClick ? 1 : 0, *FocusAfterClick);
					ASSERT_THAT(IsTrue(LineAfterClick == TEXT("Hob.Meet.010") && !bTypingAfterClick, *Evidence));
					ASSERT_THAT(IsTrue(IsFocused(FindBox()), *Evidence));
				});
			Click(&PointOnTheBox, EKeys::LeftMouseButton);
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(LineAfterClick == TEXT("Hob.Meet.020")));
					ASSERT_THAT(IsTrue(bTypingAfterClick));
				});
			// This click finishes the typing, so the replies show and the first one takes the focus.
			Click(&PointOnTheBox, EKeys::LeftMouseButton);
			TestCommandBuilder.Then(
				[this]()
				{
					const FString Evidence =
						FString::Printf(TEXT("click that showed the replies: reply %d, widget %s"), ReplyAfterClick, *FocusAfterClick);
					ASSERT_THAT(IsTrue(ReplyAfterClick == 0, *Evidence));
					VestigeTestSlate::SendKey(EKeys::Down);
				});
			WaitFrames();
			TestCommandBuilder.Until(
				TEXT("Down moved on to the second reply"),
				[]()
				{
					return FindFocusedReply() == FocusedReply;
				},
				KeyTimeout);
		}

		TEST_METHOD(ALeftClickOutsideTheBoxGoesOnAndNextStillWorks)
		{
			StartTheMeeting();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(FindBox()->IsTyping()));
				});
			Click(&PointOutsideTheBox, EKeys::LeftMouseButton);
			TestCommandBuilder.Then(
				[this]()
				{
					const FString Evidence = FString::Printf(
						TEXT("click outside: line %s, typing %d, widget %s"), *LineAfterClick, bTypingAfterClick ? 1 : 0, *FocusAfterClick);
					ASSERT_THAT(IsTrue(LineAfterClick == TEXT("Hob.Meet.010") && !bTypingAfterClick, *Evidence));
					ASSERT_THAT(IsTrue(IsFocused(FindBox()), *Evidence));
					VestigeTestSlate::SendKey(EKeys::F);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(LineKey() == TEXT("Hob.Meet.020")));
				});
		}

		// Windows sends the second of two quick presses as a double click, not as a mouse down.
		TEST_METHOD(AQuickSecondClickGoesOn)
		{
			StartTheMeeting();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(FindBox()->IsTyping()));
				});
			Click(&PointOnTheBox, EKeys::LeftMouseButton);
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(LineAfterClick == TEXT("Hob.Meet.010") && !bTypingAfterClick));
					VestigeTestSlate::SendMouseDoubleClickPress(PointOnTheBox(), EKeys::LeftMouseButton);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					const FString Evidence =
						FString::Printf(TEXT("after the first click finished the line, the double click left line %s, widget %s"),
							*LineKey(), *VestigeTestSlate::DescribeFocus());
					ASSERT_THAT(IsTrue(LineKey() == TEXT("Hob.Meet.020"), *Evidence));
					ASSERT_THAT(IsTrue(IsFocused(FindBox()), *Evidence));
				});
		}

		// The last line's click may land anywhere in the window: the box closes and the farmer has the keys again.
		TEST_METHOD(ALeftClickOutsideTheBoxOnTheLastLineEndsTheTalk)
		{
			FocusTheSecondReply();
			// Picks the reply, finishes the answer, goes on to the last line and finishes it.
			for (int32 Press = 0; Press < 4; ++Press)
			{
				TestCommandBuilder.Then(
					[]()
					{
						VestigeTestSlate::SendKey(EKeys::F);
					});
				WaitFrames();
			}
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(LineKey() == TEXT("Hob.Meet.030") && !FindBox()->IsTyping(), *LineKey()));
					ASSERT_THAT(IsTrue(FindTalk()->IsLastLine()));
				});
			Click(&PointOutsideTheBox, EKeys::LeftMouseButton);
			TestCommandBuilder.Until(
				TEXT("the talk ended, the box closed and the game has the input"),
				[]()
				{
					return !FindTalk()->IsInConversation() && !FindBox()->IsActivated() && IsBackInTheGame();
				},
				KeyTimeout);
			TestCommandBuilder
				.Then(
					[]()
					{
						VestigeTestSlate::SendKey(EKeys::Tab);
					})
				.Until(
					TEXT("the farmer's bag key works"),
					[]()
					{
						return IsBagOpen();
					},
					KeyTimeout);
			WaitFrames();
			// Closes it again for the next method, which shares the game.
			TestCommandBuilder
				.Then(
					[]()
					{
						VestigeTestSlate::SendKey(EKeys::Tab);
					})
				.Until(
					TEXT("the bag is closed"),
					[]()
					{
						return !IsBagOpen();
					},
					KeyTimeout);
		}

		TEST_METHOD(ARightClickOnTheBoxKeepsNextWorking) { ExpectNextToWorkAfterAClick(&PointOnTheBox, EKeys::RightMouseButton); }
	};
} // namespace VestigeDialogueInputTests

#endif // WITH_DEV_AUTOMATION_TESTS
