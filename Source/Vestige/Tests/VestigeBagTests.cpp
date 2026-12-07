// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "Components/HorizontalBox.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeBagSlotButton.h"
#include "UI/VestigeBagWidget.h"
#include "UI/VestigeItemSlotWidget.h"
#include "UI/VestigeLayoutWidget.h"
#include "UI/VestigeSlotPick.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeBagTests
{
	const TCHAR* const BagWidgetPath = TEXT("/Game/Vestige/UI/WBP_Bag.WBP_Bag_C");

	/** The value of an object property of Object that the C++ keeps private, read by reflection as a Blueprint's defaults set it. */
	template <typename T> T* ReadObjectProperty(const UObject* Object, const UClass* Owner, const TCHAR* Name)
	{
		const FObjectProperty* Property = FindFProperty<FObjectProperty>(Owner, Name);
		return Property ? Cast<T>(Property->GetObjectPropertyValue_InContainer(Object)) : nullptr;
	}

	/** Moving stacks by pick then place (FVestigeSlotPick), and the bag screen that shows it. */
	TEST_CLASS(Bag, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeContentCatalog* Catalog = nullptr;
		UVestigeBagWidget* Screen = nullptr;
		UVestigeInventoryComponent* Inventory = nullptr;
		const UVestigeItemData* Hoe = nullptr;
		const UVestigeItemData* Seeds = nullptr;
		const UVestigeItemData* Can = nullptr;
		UWidget* FocusTargetOnActivation = nullptr;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			Hoe = &MakeItem(TEXT("Hoe"), 1);
			Seeds = &MakeItem(TEXT("Seeds"), 10);
			Can = &MakeItem(TEXT("Can"), 1);

			AActor& Owner = Spawner.SpawnActor<AActor>();
			Inventory = NewObject<UVestigeInventoryComponent>(&Owner);
			Inventory->ResetForTests(27);
			FVestigeInventorySaveData Start;
			Start.Slots = {
				{0, Hoe->GetContentId(), 1}, {1, Seeds->GetContentId(), 9}, {11, Seeds->GetContentId(), 4}, {12, Can->GetContentId(), 1}};
			ASSERT_THAT(IsTrue(Inventory->RestoreFromSaveData(Start) == 0));

			// A widget finds the player through its local player's controller.
			ASSERT_THAT(IsNotNull(GEngine));
			ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine, GEngine->LocalPlayerClass);
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.Player = LocalPlayer;
			LocalPlayer->PlayerController = &Controller;

			UClass* BagClass = LoadClass<UVestigeBagWidget>(nullptr, BagWidgetPath);
			ASSERT_THAT(IsNotNull(BagClass));
			Screen = CreateWidget<UVestigeBagWidget>(&Controller, BagClass);
			ASSERT_THAT(IsNotNull(Screen));
			Screen->SetInventoryForTests(Inventory);
			Screen->SetDeviceForTests(EVestigeHintDevice::KeyboardAndMouse);
		}

		const UVestigeItemData& MakeItem(const TCHAR* Name, int32 StackSize)
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(*FString::Printf(TEXT("Test.%s"), Name));
			Item.SetDisplayNameForTests(FText::FromString(Name));
			Item.SetMaxStackSizeForTests(StackSize);
			Catalog->AddForTests(Item);
			return Item;
		}

		/** Opens the screen as the layout's stack does. */
		bool Open()
		{
			Screen->ActivateWidget();
			return Screen->IsActivated();
		}

		UVestigeBagSlotButton* GetButton(int32 Index) const
		{
			const TArray<TObjectPtr<UVestigeBagSlotButton>>& Buttons = Screen->GetSlotButtons();
			return Buttons.IsValidIndex(Index) ? Buttons[Index].Get() : nullptr;
		}

		// ---- The pick, without a widget ----

		TEST_METHOD(APressPicksAStack)
		{
			FVestigeSlotPick Pick;

			ASSERT_THAT(IsTrue(Pick.Press(1, *Inventory) == EVestigeSlotPress::Picked));

			ASSERT_THAT(IsTrue(Pick.GetPickedSlot() == 1));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[1].Count == 9));
		}

		TEST_METHOD(APressOnAnEmptySlotPicksNothing)
		{
			FVestigeSlotPick Pick;

			ASSERT_THAT(IsTrue(Pick.Press(5, *Inventory) == EVestigeSlotPress::Nothing));
			ASSERT_THAT(IsTrue(Pick.Press(-1, *Inventory) == EVestigeSlotPress::Nothing));
			ASSERT_THAT(IsTrue(Pick.Press(99, *Inventory) == EVestigeSlotPress::Nothing));

			ASSERT_THAT(IsTrue(Pick.GetPickedSlot() == INDEX_NONE));
		}

		TEST_METHOD(APressOnAnotherSlotPlacesThePick)
		{
			FVestigeSlotPick Pick;
			Pick.Press(1, *Inventory);

			ASSERT_THAT(IsTrue(Pick.Press(20, *Inventory) == EVestigeSlotPress::Placed));

			ASSERT_THAT(IsTrue(Pick.GetPickedSlot() == INDEX_NONE));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[1].IsEmpty()));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[20].Count == 9));
		}

		TEST_METHOD(APlaceOnAnotherItemSwapsThem)
		{
			FVestigeSlotPick Pick;
			Pick.Press(0, *Inventory);

			ASSERT_THAT(IsTrue(Pick.Press(1, *Inventory) == EVestigeSlotPress::Placed));

			ASSERT_THAT(IsTrue(Inventory->GetSlots()[0].Item == Seeds));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[1].Item == Hoe));
		}

		TEST_METHOD(APlaceOnTheSameItemTopsItUp)
		{
			FVestigeSlotPick Pick;
			Pick.Press(11, *Inventory);

			ASSERT_THAT(IsTrue(Pick.Press(1, *Inventory) == EVestigeSlotPress::Placed));

			// 9 + 4 over a stack of 10: one moves, three stay.
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[1].Count == 10));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[11].Count == 3));
		}

		TEST_METHOD(APressOnThePickedSlotPutsItDown)
		{
			FVestigeSlotPick Pick;
			Pick.Press(1, *Inventory);

			ASSERT_THAT(IsTrue(Pick.Press(1, *Inventory) == EVestigeSlotPress::PutDown));

			ASSERT_THAT(IsTrue(Pick.GetPickedSlot() == INDEX_NONE));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[1].Count == 9));
		}

		TEST_METHOD(BackCancelsAPickThenCloses)
		{
			FVestigeSlotPick Pick;
			Pick.Press(1, *Inventory);

			// The first back only cancels; with nothing picked it says so, so the screen closes.
			ASSERT_THAT(IsTrue(Pick.Back()));
			ASSERT_THAT(IsTrue(Pick.GetPickedSlot() == INDEX_NONE));
			ASSERT_THAT(IsFalse(Pick.Back()));
		}

		TEST_METHOD(APickWhoseSlotEmptiesIsDropped)
		{
			FVestigeSlotPick Pick;
			Pick.Press(0, *Inventory);
			ASSERT_THAT(IsTrue(Inventory->RemoveItemFromSlot(0, 1)));

			Pick.DropIfGone(*Inventory);

			ASSERT_THAT(IsTrue(Pick.GetPickedSlot() == INDEX_NONE));

			// A pick whose slot still holds a stack stays.
			Pick.Press(1, *Inventory);
			Pick.DropIfGone(*Inventory);
			ASSERT_THAT(IsTrue(Pick.GetPickedSlot() == 1));
		}

		// ---- The screen ----

		TEST_METHOD(TheBagTakesTheMenuInput)
		{
			const TOptional<FUIInputConfig> Config = Screen->GetDesiredInputConfig();

			ASSERT_THAT(IsTrue(Config.IsSet()));
			ASSERT_THAT(IsTrue(Config->GetInputMode() == ECommonInputMode::Menu));
			// The game's A button must still reach Common UI's analog cursor only through the screen, never capture the mouse.
			ASSERT_THAT(IsTrue(Config->GetMouseCaptureMode() == EMouseCaptureMode::NoCapture));
		}

		TEST_METHOD(TheBagHoldsTheClockWhileActive)
		{
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			ASSERT_THAT(IsFalse(Clock->IsHeld()));

			ASSERT_THAT(IsTrue(Open()));
			ASSERT_THAT(IsTrue(Clock->IsHeld()));

			Screen->DeactivateWidget();
			ASSERT_THAT(IsFalse(Clock->IsHeld()));
		}

		TEST_METHOD(TheBagReleasesOnlyItsOwnHold)
		{
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			Clock->Hold(TEXT("Talk"));
			ASSERT_THAT(IsTrue(Open()));

			Screen->DeactivateWidget();

			// A talk that began before the bag still holds the clock.
			ASSERT_THAT(IsTrue(Clock->IsHeld()));
			Clock->Release(TEXT("Talk"));
			ASSERT_THAT(IsFalse(Clock->IsHeld()));
		}

		TEST_METHOD(ClosingTwiceReleasesTheClockOnce)
		{
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
			ASSERT_THAT(IsTrue(Open()));

			Screen->DeactivateWidget();
			Screen->DeactivateWidget();

			ASSERT_THAT(IsFalse(Clock->IsHeld()));
		}

		TEST_METHOD(TheBagContextOutranksThePawns)
		{
			const UBlueprintGeneratedClass* BagClass = Cast<UBlueprintGeneratedClass>(Screen->GetClass());
			ASSERT_THAT(IsNotNull(BagClass));
			const FIntProperty* Priority =
				FindFProperty<FIntProperty>(UCommonActivatableWidget::StaticClass(), TEXT("InputMappingPriority"));
			ASSERT_THAT(IsNotNull(Priority));

			ASSERT_THAT(IsTrue(
				Priority->GetPropertyValue_InContainer(Screen->GetClass()->GetDefaultObject()) == VestigeUI::ScreenInputMappingPriority));
			// The pawn's contexts apply at 0 and 1, so the bag's keys win the ones they share.
			ASSERT_THAT(IsTrue(VestigeUI::ScreenInputMappingPriority > 1));
		}

		TEST_METHOD(TheBagClosesWithTheKeyThatOpensIt)
		{
			const UInputMappingContext* BagContext = ReadObjectProperty<UInputMappingContext>(
				Screen->GetClass()->GetDefaultObject(), UCommonActivatableWidget::StaticClass(), TEXT("InputMapping"));
			const UInputAction* BagAction = ReadObjectProperty<UInputAction>(
				Screen->GetClass()->GetDefaultObject(), UVestigeBagWidget::StaticClass(), TEXT("BagAction"));
			const UInputAction* BackAction = ReadObjectProperty<UInputAction>(
				Screen->GetClass()->GetDefaultObject(), UVestigeBagWidget::StaticClass(), TEXT("BackAction"));
			ASSERT_THAT(IsNotNull(BagContext));
			ASSERT_THAT(IsNotNull(BagAction));
			ASSERT_THAT(IsNotNull(BackAction));

			TSet<FKey> CloseKeys;
			TSet<FKey> BackKeys;
			for (const FEnhancedActionKeyMapping& Mapping : BagContext->GetMappings())
			{
				if (Mapping.Action == BagAction)
				{
					CloseKeys.Add(Mapping.Key);
				}
				else if (Mapping.Action == BackAction)
				{
					BackKeys.Add(Mapping.Key);
				}
			}

			// Tab and the gamepad's Y open and close; Escape and B cancel, then close.
			ASSERT_THAT(IsTrue(CloseKeys.Contains(EKeys::Tab)));
			ASSERT_THAT(IsTrue(CloseKeys.Contains(EKeys::Gamepad_FaceButton_Top)));
			ASSERT_THAT(IsTrue(BackKeys.Contains(EKeys::Escape)));
			ASSERT_THAT(IsTrue(BackKeys.Contains(EKeys::Gamepad_FaceButton_Right)));
		}

		TEST_METHOD(PressingCloseDropsAPickAndCloses)
		{
			ASSERT_THAT(IsTrue(Open()));
			Screen->PressSlotForTests(1);
			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == 1));

			Screen->PressClose();

			ASSERT_THAT(IsFalse(Screen->IsActivated()));
			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == INDEX_NONE));
			// Nothing moved.
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[1].Count == 9));
		}

		TEST_METHOD(PressingBackCancelsAPickThenCloses)
		{
			ASSERT_THAT(IsTrue(Open()));
			Screen->PressSlotForTests(1);

			Screen->PressBack();
			ASSERT_THAT(IsTrue(Screen->IsActivated()));
			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == INDEX_NONE));
			ASSERT_THAT(IsFalse(GetButton(1)->GetSlotView()->IsPicked()));

			Screen->PressBack();
			ASSERT_THAT(IsFalse(Screen->IsActivated()));
		}

		TEST_METHOD(TheBagShowsEverySlotInRowsOfTheHotbar)
		{
			ASSERT_THAT(IsTrue(Open()));

			ASSERT_THAT(IsTrue(Screen->GetSlotButtons().Num() == 27));
			const UHorizontalBox* HotbarRow = Cast<UHorizontalBox>(Screen->GetWidgetFromName(TEXT("HotbarRow")));
			const UUniformGridPanel* Grid = Cast<UUniformGridPanel>(Screen->GetWidgetFromName(TEXT("BagGrid")));
			ASSERT_THAT(IsNotNull(HotbarRow));
			ASSERT_THAT(IsNotNull(Grid));
			// The first row is the hotbar, in the row where the hotbar sits when the bag is closed; the other two are the grid.
			ASSERT_THAT(IsTrue(HotbarRow->GetChildrenCount() == 9));
			ASSERT_THAT(IsTrue(Grid->GetChildrenCount() == 18));
			for (int32 Index = 0; Index < 27; ++Index)
			{
				ASSERT_THAT(IsNotNull(GetButton(Index)));
				ASSERT_THAT(IsTrue(GetButton(Index)->GetSlotIndex() == Index));
			}
			for (int32 Index = 9; Index < 27; ++Index)
			{
				const UUniformGridSlot* GridSlot = Cast<UUniformGridSlot>(GetButton(Index)->Slot);
				ASSERT_THAT(IsNotNull(GridSlot));
				ASSERT_THAT(IsTrue(GridSlot->GetRow() == (Index - 9) / 9));
				ASSERT_THAT(IsTrue(GridSlot->GetColumn() == (Index - 9) % 9));
			}
		}

		TEST_METHOD(TheBagShowsWhatTheInventoryHolds)
		{
			ASSERT_THAT(IsTrue(Open()));

			ASSERT_THAT(AreEqual(GetButton(1)->GetSlotView()->GetCountTextForTests().ToString(), FString(TEXT("9"))));
			ASSERT_THAT(IsTrue(GetButton(0)->GetSlotView()->GetIconLookForTests() != EVestigeSlotIconLook::None));
			ASSERT_THAT(IsTrue(GetButton(2)->GetSlotView()->GetIconLookForTests() == EVestigeSlotIconLook::None));
			ASSERT_THAT(IsTrue(GetButton(0)->GetSlotView()->IsSelected()));
			ASSERT_THAT(IsFalse(GetButton(1)->GetSlotView()->IsSelected()));

			// A change while it is open shows at once.
			ASSERT_THAT(IsTrue(Inventory->MoveStack(1, 20)));
			ASSERT_THAT(IsTrue(GetButton(1)->GetSlotView()->GetIconLookForTests() == EVestigeSlotIconLook::None));
			ASSERT_THAT(AreEqual(GetButton(20)->GetSlotView()->GetCountTextForTests().ToString(), FString(TEXT("9"))));
		}

		TEST_METHOD(TheFocusStartsOnTheHand)
		{
			ASSERT_THAT(IsTrue(Inventory->SelectHotbarSlot(3)));
			// Common UI asks for the focus target while the first OnActivated() broadcasts, so that is when it is read.
			Screen->OnActivated().AddLambda(
				[this]()
				{
					FocusTargetOnActivation = Screen->GetDesiredFocusTarget();
				});

			ASSERT_THAT(IsTrue(Open()));

			ASSERT_THAT(IsNotNull(FocusTargetOnActivation));
			ASSERT_THAT(IsTrue(FocusTargetOnActivation == GetButton(3)));
		}

		TEST_METHOD(TheSlotButtonAllowsDrag)
		{
			ASSERT_THAT(IsTrue(Open()));

			ASSERT_THAT(IsTrue(GetButton(0)->IsDragAllowedForTests()));
		}

		TEST_METHOD(APressOnTheButtonsPicksAndPlaces)
		{
			ASSERT_THAT(IsTrue(Open()));

			GetButton(1)->OnSlotPressed.Broadcast(1);
			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == 1));
			ASSERT_THAT(IsTrue(GetButton(1)->GetSlotView()->IsPicked()));

			GetButton(2)->OnSlotPressed.Broadcast(2);

			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == INDEX_NONE));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[2].Count == 9));
			ASSERT_THAT(IsFalse(GetButton(1)->GetSlotView()->IsPicked()));
		}

		TEST_METHOD(ADragMovesOnTheSameRules)
		{
			ASSERT_THAT(IsTrue(Open()));

			GetButton(11)->OnSlotDragStarted.Broadcast(11);
			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == 11));
			GetButton(1)->OnSlotDropped.Broadcast(11, 1);

			// The same top-up a pair of clicks makes.
			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == INDEX_NONE));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[1].Count == 10));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[11].Count == 3));
		}

		TEST_METHOD(ADragDroppedOnItsOwnSlotPutsItDown)
		{
			ASSERT_THAT(IsTrue(Open()));

			GetButton(1)->OnSlotDragStarted.Broadcast(1);
			GetButton(1)->OnSlotDropped.Broadcast(1, 1);

			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == INDEX_NONE));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[1].Count == 9));
		}

		TEST_METHOD(ADragReleasedOverNoSlotDropsThePick)
		{
			ASSERT_THAT(IsTrue(Open()));
			GetButton(1)->OnSlotDragStarted.Broadcast(1);

			GetButton(1)->OnSlotDragCancelled.Broadcast(1);

			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == INDEX_NONE));
			ASSERT_THAT(IsFalse(GetButton(1)->GetSlotView()->IsPicked()));
			ASSERT_THAT(IsTrue(Inventory->GetSlots()[1].Count == 9));
		}

		TEST_METHOD(APickWhoseStackLeavesWhileOpenIsDropped)
		{
			ASSERT_THAT(IsTrue(Open()));
			Screen->PressSlotForTests(0);
			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == 0));

			ASSERT_THAT(IsTrue(Inventory->RemoveItemFromSlot(0, 1)));

			ASSERT_THAT(IsTrue(Screen->GetPickedSlot() == INDEX_NONE));
			ASSERT_THAT(IsFalse(GetButton(0)->GetSlotView()->IsPicked()));
		}

		TEST_METHOD(TheDetailShowsTheFocusedItemAndCount)
		{
			ASSERT_THAT(IsTrue(Open()));

			GetButton(1)->OnSlotFocused.Broadcast(1);
			ASSERT_THAT(IsTrue(Screen->IsDetailShownForTests()));
			ASSERT_THAT(AreEqual(Screen->GetDetailTextForTests().ToString(), FString(TEXT("Seeds ×9"))));

			// One item: the name alone. An empty slot: nothing.
			GetButton(0)->OnSlotFocused.Broadcast(0);
			ASSERT_THAT(AreEqual(Screen->GetDetailTextForTests().ToString(), FString(TEXT("Hoe"))));
			GetButton(5)->OnSlotFocused.Broadcast(5);
			ASSERT_THAT(IsFalse(Screen->IsDetailShownForTests()));
		}

		TEST_METHOD(TheHintNamesTheNextPress)
		{
			ASSERT_THAT(AreEqual(UVestigeBagWidget::FormatHint(
									 EVestigeHintDevice::Gamepad, false, FText::FromString(TEXT("Y")), FText::FromString(TEXT("B")))
									 .ToString(),
				FString(TEXT("A Move   B Close"))));
			ASSERT_THAT(AreEqual(
				UVestigeBagWidget::FormatHint(EVestigeHintDevice::Gamepad, true, FText::FromString(TEXT("Y")), FText::FromString(TEXT("B")))
					.ToString(),
				FString(TEXT("A Place   B Cancel"))));
			ASSERT_THAT(AreEqual(UVestigeBagWidget::FormatHint(EVestigeHintDevice::KeyboardAndMouse, false, FText::FromString(TEXT("Tab")),
									 FText::FromString(TEXT("Esc")))
									 .ToString(),
				FString(TEXT("Click Move   Tab Close"))));
			ASSERT_THAT(AreEqual(UVestigeBagWidget::FormatHint(EVestigeHintDevice::KeyboardAndMouse, true, FText::FromString(TEXT("Tab")),
									 FText::FromString(TEXT("Esc")))
									 .ToString(),
				FString(TEXT("Click Place   Esc Cancel"))));
		}

		TEST_METHOD(TheShownHintChangesWithThePick)
		{
			ASSERT_THAT(IsTrue(Open()));
			const FString Idle = Screen->GetHintTextForTests().ToString();
			ASSERT_THAT(IsTrue(Idle.StartsWith(TEXT("Click Move"))));

			Screen->PressSlotForTests(1);
			ASSERT_THAT(IsTrue(Screen->GetHintTextForTests().ToString().StartsWith(TEXT("Click Place"))));

			Screen->PressBack();
			ASSERT_THAT(AreEqual(Screen->GetHintTextForTests().ToString(), Idle));

			Screen->SetDeviceForTests(EVestigeHintDevice::Gamepad);
			ASSERT_THAT(IsTrue(Screen->GetHintTextForTests().ToString().StartsWith(TEXT("A Move"))));
		}

		TEST_METHOD(ABagWithoutAnInventoryClosesItself)
		{
			Screen->SetInventoryForTests(nullptr);
			TestRunner->AddExpectedMessagePlain(TEXT("no inventory"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 1);
			UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));

			Screen->ActivateWidget();

			ASSERT_THAT(IsFalse(Screen->IsActivated()));
			ASSERT_THAT(IsFalse(Clock->IsHeld()));
			ASSERT_THAT(IsTrue(Screen->GetSlotButtons().IsEmpty()));
		}
	};
}

#endif
