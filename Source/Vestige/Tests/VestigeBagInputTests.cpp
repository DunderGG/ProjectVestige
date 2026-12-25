// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CommonActivatableWidget.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Player/VestigePlayerCharacter.h"
#include "Tests/VestigeTestGame.h"
#include "Tests/VestigeTestSlate.h"
#include "UI/VestigeBagSlotButton.h"
#include "UI/VestigeBagWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeBagInputTests
{
	/** How long the game gets to show the HUD, open the bag and focus a slot. */
	const FTimespan SetupTimeout = FTimespan::FromSeconds(15.0);

	/** How long a key gets to close the bag. A bug shows as this running out, so it is short. */
	const FTimespan KeyTimeout = FTimespan::FromSeconds(3.0);

	using VestigeTestGame::FindGameWorld;

	APlayerController* FindController()
	{
		const UWorld* World = FindGameWorld();
		return World ? World->GetFirstPlayerController() : nullptr;
	}

	AVestigePlayerCharacter* FindFarmer()
	{
		const APlayerController* Controller = FindController();
		return Controller ? Cast<AVestigePlayerCharacter>(Controller->GetPawn()) : nullptr;
	}

	/** The bag screen the HUD made in the game, or none before the first request. */
	UVestigeBagWidget* FindBag()
	{
		const UWorld* World = FindGameWorld();
		for (TObjectIterator<UVestigeBagWidget> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World)
			{
				return *It;
			}
		}
		return nullptr;
	}

	bool IsBagOpen()
	{
		const UVestigeBagWidget* Bag = FindBag();
		return Bag && Bag->IsActivated();
	}

	/** The index user 0's Slate focus is on a slot button of, or INDEX_NONE. */
	int32 FindFocusedSlot()
	{
		const UVestigeBagWidget* Bag = FindBag();
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (!Bag || !LocalPlayer || !FSlateApplication::IsInitialized())
		{
			return INDEX_NONE;
		}
		const int32 UserIndex = LocalPlayer->GetControllerId();
		const TArray<TObjectPtr<UVestigeBagSlotButton>>& Buttons = Bag->GetSlotButtons();
		for (int32 Index = 0; Index < Buttons.Num(); ++Index)
		{
			const TSharedPtr<SWidget> Widget = Buttons[Index] ? Buttons[Index]->GetCachedWidget() : nullptr;
			if (Widget
				&& (FSlateApplication::Get().GetUserFocusedWidget(UserIndex) == Widget
					|| FSlateApplication::Get().HasUserFocusedDescendants(Widget.ToSharedRef(), UserIndex)))
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	/** Sets user 0's Slate focus on the slot's button. */
	bool FocusSlot(int32 SlotIndex)
	{
		const UVestigeBagWidget* Bag = FindBag();
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (!Bag || !LocalPlayer || !Bag->GetSlotButtons().IsValidIndex(SlotIndex) || !FSlateApplication::IsInitialized())
		{
			return false;
		}
		const TSharedPtr<SWidget> Widget = Bag->GetSlotButtons()[SlotIndex]->GetCachedWidget();
		return Widget && FSlateApplication::Get().SetUserFocus(LocalPlayer->GetControllerId(), Widget);
	}

	/** Presses and releases Key through all of Slate, as the keyboard or the pad does, so the key reaches the game viewport and Common UI's router. */
	void SendKey(const FKey& Key)
	{
		const APlayerController* Controller = FindController();
		const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
		if (!LocalPlayer || !FSlateApplication::IsInitialized())
		{
			return;
		}
		FSlateApplication& Slate = FSlateApplication::Get();
		const FKeyEvent Event(Key, FModifierKeysState(), LocalPlayer->GetControllerId(), false, 0, 0);
		Slate.ProcessKeyDownEvent(Event);
		Slate.ProcessKeyUpEvent(Event);
	}

	/** Frames to let pass after a key or a click, so a focus change or an input mode switch has landed. */
	constexpr int32 SettleFrames = 10;

	UVestigeInventoryComponent* FindInventory()
	{
		const APlayerController* Controller = FindController();
		const APlayerState* PlayerState = Controller ? Controller->PlayerState.Get() : nullptr;
		return PlayerState ? PlayerState->FindComponentByClass<UVestigeInventoryComponent>() : nullptr;
	}

	/** Whether the point is on one of the bag's slots. */
	bool IsOnASlot(const FVector2D& Position)
	{
		for (const UVestigeBagSlotButton* Button : FindBag()->GetSlotButtons())
		{
			if (Button->GetCachedGeometry().IsUnderLocation(Position))
			{
				return true;
			}
		}
		return false;
	}

	/** The bag's title: a point of the panel where no slot is. */
	FVector2D PointOnThePanel()
	{
		return VestigeTestSlate::PointOn(FindBag()->GetWidgetFromName(TEXT("TitleText")), 0.5, 0.5);
	}

	/** The left edge of the screen, outside the panel. */
	FVector2D PointOutsideThePanel()
	{
		return VestigeTestSlate::PointOn(FindBag(), 0.03, 0.5);
	}

	/** Keys sent to the bag in the running game, while a slot button has the focus. Runs only in an off-screen game (Tools/Verify-Vestige.ps1 -Game). */
	TEST_CLASS_WITH_FLAGS(BagInput, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		/** The slot the focus was on before a key moved it. */
		int32 StartSlot = INDEX_NONE;

		/** What a click beside the slots left behind, read after the frames that follow it. */
		int32 FramesWaited = 0;
		int32 SlotAfterClick = INDEX_NONE;
		FString FocusAfterClick;
		int32 PickedAfterClick = INDEX_NONE;
		int32 PickSource = INDEX_NONE;
		const UVestigeItemData* PickedItem = nullptr;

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

		/** Opens the bag and switches Common UI to the keyboard and mouse, which asks for the desired focus again. */
		void OpenTheBagForTheMouse()
		{
			OpenTheBagWithAFocusedSlot();
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::LeftShift);
				});
			WaitFrames();
		}

		/** A hotbar slot that isn't the one the screen wants focused, with a slot to its right. */
		int32 FindASlotAwayFromTheDesiredOne() const
		{
			const UVestigeInventoryComponent* Inventory = FindInventory();
			const int32 Selected = Inventory->GetSelectedHotbarSlot();
			return Selected + 3 < Inventory->GetHotbarSlotCount() ? Selected + 2 : 1;
		}

		/** Clicks a point beside the slots with one slot focused: the slot keeps the focus and an arrow moves on from it. */
		void ExpectAClickToKeepTheSlot(TFunction<FVector2D()> Point, FKey MouseButton)
		{
			OpenTheBagForTheMouse();
			TestCommandBuilder.Then(
				[this]()
				{
					StartSlot = FindASlotAwayFromTheDesiredOne();
					FocusSlot(StartSlot);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this, Point, MouseButton]()
				{
					ASSERT_THAT(IsTrue(FindFocusedSlot() == StartSlot));
					const FVector2D Position = Point();
					ASSERT_THAT(IsFalse(IsOnASlot(Position)));
					VestigeTestSlate::SendClick(Position, MouseButton);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					SlotAfterClick = FindFocusedSlot();
					FocusAfterClick = VestigeTestSlate::DescribeFocus();
					SendKey(EKeys::Right);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					const FString Evidence = FString::Printf(
						TEXT("slot %d focused; after the click slot %d, widget %s; after Right slot %d, widget %s; bag open %d"), StartSlot,
						SlotAfterClick, *FocusAfterClick, FindFocusedSlot(), *VestigeTestSlate::DescribeFocus(), IsBagOpen() ? 1 : 0);
					ASSERT_THAT(IsTrue(IsBagOpen(), *Evidence));
					ASSERT_THAT(IsTrue(SlotAfterClick == StartSlot, *Evidence));
					ASSERT_THAT(IsTrue(FindFocusedSlot() == StartSlot + 1, *Evidence));
				});
		}

		/** Closes a bag an earlier method left open, then opens it with the farmer's request and waits until its keys work and a slot has the focus. */
		void OpenTheBagWithAFocusedSlot()
		{
			TestCommandBuilder
				.Until(
					TEXT("the farmer is in the game"),
					[]()
					{
						return FindFarmer() != nullptr;
					},
					SetupTimeout)
				.Then(
					[]()
					{
						if (UVestigeBagWidget* Open = FindBag(); Open && Open->IsActivated())
						{
							Open->DeactivateWidget();
						}
					})
				.Until(
					TEXT("the bag is closed"),
					[]()
					{
						return !IsBagOpen();
					},
					SetupTimeout)
				.Then(
					[]()
					{
						FindFarmer()->RequestBag();
					})
				.Until(
					TEXT("the bag is open"),
					[]()
					{
						return IsBagOpen();
					},
					SetupTimeout)
				.Until(
					TEXT("the bag's keys are mapped"),
					[]()
					{
						const ULocalPlayer* LocalPlayer = FindController()->GetLocalPlayer();
						const UEnhancedInputLocalPlayerSubsystem* Input =
							LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
						const FObjectProperty* Property =
							FindFProperty<FObjectProperty>(UCommonActivatableWidget::StaticClass(), TEXT("InputMapping"));
						const UInputMappingContext* Mapping =
							Property ? Cast<UInputMappingContext>(Property->GetObjectPropertyValue_InContainer(FindBag())) : nullptr;
						return Input && Mapping && Input->HasMappingContext(Mapping);
					},
					SetupTimeout)
				.Until(
					TEXT("Common UI put the focus on a slot"),
					[]()
					{
						return FindFocusedSlot() != INDEX_NONE;
					},
					SetupTimeout)
				.Then(
					[]()
					{
						// The hand's slot is where the gamepad starts; the key must work wherever the focus is.
						FocusSlot(FindFocusedSlot());
					});
		}

		/** Sends Key and expects the bag to close within a few frames. */
		void ExpectKeyToCloseTheBag(const FKey& Key)
		{
			OpenTheBagWithAFocusedSlot();
			TestCommandBuilder
				.Then(
					[Key]()
					{
						SendKey(Key);
					})
				.Until(
					TEXT("the key closed the bag"),
					[]()
					{
						return !IsBagOpen();
					},
					KeyTimeout);
		}

		// Fails before the fix: the focused slot's button takes Tab as "focus the next widget", so the key never reaches the bag's action.
		TEST_METHOD(TabClosesTheBagWhileASlotHasFocus)
		{
			ExpectKeyToCloseTheBag(EKeys::Tab);
		}

		TEST_METHOD(GamepadYClosesTheBagWhileASlotHasFocus)
		{
			ExpectKeyToCloseTheBag(EKeys::Gamepad_FaceButton_Top);
		}

		TEST_METHOD(GamepadBClosesTheBagWithNothingPicked)
		{
			ExpectKeyToCloseTheBag(EKeys::Gamepad_FaceButton_Right);
		}

		TEST_METHOD(EscapeClosesTheBag)
		{
			ExpectKeyToCloseTheBag(EKeys::Escape);
		}

		TEST_METHOD(ALeftClickOnThePanelKeepsTheSlotsFocus) { ExpectAClickToKeepTheSlot(&PointOnThePanel, EKeys::LeftMouseButton); }

		TEST_METHOD(ARightClickOutsideThePanelKeepsTheSlotsFocus)
		{
			ExpectAClickToKeepTheSlot(&PointOutsideThePanel, EKeys::RightMouseButton);
		}

		// The pointer rests on one slot while the keys have moved on: a right click does nothing, so the keys' slot keeps the focus.
		TEST_METHOD(ARightClickOnASlotLeavesTheFocusWithTheKeys)
		{
			OpenTheBagForTheMouse();
			TestCommandBuilder.Then(
				[this]()
				{
					StartSlot = FindASlotAwayFromTheDesiredOne();
					VestigeTestSlate::SendMouseMove(VestigeTestSlate::PointOn(FindBag()->GetSlotButtons()[StartSlot], 0.5, 0.5));
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(FindFocusedSlot() == StartSlot));
					FocusSlot(StartSlot + 1);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(FindFocusedSlot() == StartSlot + 1));
					VestigeTestSlate::SendMousePress(
						VestigeTestSlate::PointOn(FindBag()->GetSlotButtons()[StartSlot], 0.5, 0.5), EKeys::RightMouseButton);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					const FString Evidence = FString::Printf(TEXT("keys on slot %d, right click on slot %d; focus on slot %d, widget %s"),
						StartSlot + 1, StartSlot, FindFocusedSlot(), *VestigeTestSlate::DescribeFocus());
					ASSERT_THAT(IsTrue(IsBagOpen(), *Evidence));
					ASSERT_THAT(IsTrue(FindFocusedSlot() == StartSlot + 1, *Evidence));
				});
		}

		TEST_METHOD(APickedStackSurvivesAClickBesideTheSlots)
		{
			OpenTheBagForTheMouse();
			TestCommandBuilder.Then(
				[this]()
				{
					const UVestigeInventoryComponent* Inventory = FindInventory();
					const TArray<FVestigeInventorySlot>& Slots = Inventory->GetSlots();
					PickSource = Slots.IndexOfByPredicate(
						[](const FVestigeInventorySlot& InventorySlot)
						{
							return InventorySlot.Item != nullptr;
						});
					StartSlot = INDEX_NONE;
					for (int32 Index = 0; Index < Inventory->GetHotbarSlotCount(); ++Index)
					{
						if (!Slots[Index].Item && Index != Inventory->GetSelectedHotbarSlot())
						{
							StartSlot = Index;
							break;
						}
					}
					ASSERT_THAT(IsTrue(PickSource != INDEX_NONE && StartSlot != INDEX_NONE));
					PickedItem = Slots[PickSource].Item.Get();
					FocusSlot(PickSource);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[]()
				{
					SendKey(EKeys::Enter);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(FindBag()->GetPickedSlot() == PickSource));
					FocusSlot(StartSlot);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(FindFocusedSlot() == StartSlot));
					VestigeTestSlate::SendClick(PointOnThePanel(), EKeys::LeftMouseButton);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					SlotAfterClick = FindFocusedSlot();
					FocusAfterClick = VestigeTestSlate::DescribeFocus();
					PickedAfterClick = FindBag()->GetPickedSlot();
					SendKey(EKeys::Enter);
				});
			WaitFrames();
			TestCommandBuilder.Then(
				[this]()
				{
					const bool bPlaced = FindInventory()->GetSlots()[StartSlot].Item.Get() == PickedItem;
					const FString Evidence = FString::Printf(
						TEXT("picked slot %d, focus on slot %d; after the click slot %d, widget %s, picked %d; Enter placed it %d"),
						PickSource, StartSlot, SlotAfterClick, *FocusAfterClick, PickedAfterClick, bPlaced ? 1 : 0);
					// Put the stack back for the next method.
					if (bPlaced)
					{
						FindBag()->PressSlotForTests(StartSlot);
						FindBag()->PressSlotForTests(PickSource);
					}
					ASSERT_THAT(IsTrue(PickedAfterClick == PickSource, *Evidence));
					ASSERT_THAT(IsTrue(SlotAfterClick == StartSlot, *Evidence));
					ASSERT_THAT(IsTrue(bPlaced, *Evidence));
				});
		}

		TEST_METHOD(TheArrowsStillMoveTheFocus)
		{
			OpenTheBagWithAFocusedSlot();
			TestCommandBuilder
				.Then(
					[this]()
					{
						FocusSlot(0);
						StartSlot = 0;
						SendKey(EKeys::Right);
					})
				.Until(
					TEXT("the focus moved to another slot"),
					[this]()
					{
						const int32 Slot = FindFocusedSlot();
						return Slot != INDEX_NONE && Slot != StartSlot;
					},
					KeyTimeout)
				.Then(
					[this]()
					{
						// An arrow moves the focus and nothing else: the bag stays open.
						ASSERT_THAT(IsTrue(IsBagOpen()));
					});
		}
	};
} // namespace VestigeBagInputTests

#endif // WITH_DEV_AUTOMATION_TESTS
