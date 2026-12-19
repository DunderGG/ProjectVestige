// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Content/FarmCropData.h"
#include "CQTest.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmShippingBin.h"
#include "Farming/FarmShopDispenser.h"
#include "Farming/FarmTargetingComponent.h"
#include "Farming/FarmTileState.h"
#include "Farming/FarmWell.h"
#include "Farming/VestigeBed.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "Player/VestigePlayerCharacter.h"
#include "Tests/VestigeTestInteractable.h"
#include "Tests/VestigeTestTargetCard.h"
#include "TimerManager.h"
#include "UI/VestigeGrowthMeterWidget.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeHudIdle.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeTargetCardPresenter.h"
#include "UI/VestigeTargetCardView.h"
#include "UObject/UnrealType.h"

namespace VestigeHudTargetTests
{
	TEST_CLASS(HudIdle, "Vestige")
	{
		TEST_METHOD(TipsAndLoreAlternateAndWrapIndependently)
		{
			FVestigeHudIdle Idle;
			Idle.Initialize({FText::FromString(TEXT("Tip A")), FText::FromString(TEXT("Tip B"))}, {FText::FromString(TEXT("Lore A"))});
			ASSERT_THAT(IsFalse(Idle.IsEmpty()));
			ASSERT_THAT(AreEqual(Idle.GetCurrentText().ToString(), FString(TEXT("Tip A"))));
			Idle.Advance();
			ASSERT_THAT(AreEqual(Idle.GetCurrentText().ToString(), FString(TEXT("Lore A"))));
			Idle.Advance();
			ASSERT_THAT(AreEqual(Idle.GetCurrentText().ToString(), FString(TEXT("Tip B"))));
			Idle.Advance();
			ASSERT_THAT(AreEqual(Idle.GetCurrentText().ToString(), FString(TEXT("Lore A"))));
			Idle.Advance();
			ASSERT_THAT(AreEqual(Idle.GetCurrentText().ToString(), FString(TEXT("Tip A"))));
		}

		TEST_METHOD(EmptyPoolsFallBackToTheAvailableType)
		{
			FVestigeHudIdle Idle;
			Idle.Initialize({}, {});
			ASSERT_THAT(IsTrue(Idle.IsEmpty()));
			Idle.Advance();
			ASSERT_THAT(IsTrue(Idle.IsEmpty()));
			Idle.Initialize({}, {FText::FromString(TEXT("Lore A")), FText::FromString(TEXT("Lore B"))});
			ASSERT_THAT(AreEqual(Idle.GetCurrentText().ToString(), FString(TEXT("Lore A"))));
			Idle.Advance();
			ASSERT_THAT(AreEqual(Idle.GetCurrentText().ToString(), FString(TEXT("Lore B"))));
			Idle.Initialize({FText::FromString(TEXT("Tip A")), FText::FromString(TEXT("Tip B"))}, {});
			ASSERT_THAT(AreEqual(Idle.GetCurrentText().ToString(), FString(TEXT("Tip A"))));
			Idle.Advance();
			ASSERT_THAT(AreEqual(Idle.GetCurrentText().ToString(), FString(TEXT("Tip B"))));
		}
	};

	TEST_CLASS(HudTarget, "Vestige")
	{
		FActorTestSpawner Spawner;

		void TickTimers(float Seconds)
		{
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			++GFrameCounter;
			Timers.Tick(0.f);
			++GFrameCounter;
			Timers.Tick(Seconds);
		}

		TEST_METHOD(TileDetailsDescribeTheNextActualGrowth)
		{
			UFarmCropData* Crop = NewObject<UFarmCropData>();
			Crop->SetDaysToMatureForTests(2);
			Crop->SetContaminationResponseForTests({1, 2, 0}, 0, 0);
			FFarmTileState Tile;
			Tile.Till();
			Tile.Plant(Crop);
			FVestigeTargetCardView View;
			const auto CheckDetails = [&Tile, &View](const TCHAR* Expected)
			{
				FVestigeTargetCardPresenter::FormatTile(Tile, View);
				return (View.Details.ToString() + TEXT(" ") + View.Note.ToString()).Contains(Expected);
			};
			ASSERT_THAT(IsTrue(CheckDetails(TEXT("Growth 0 / 2"))));
			ASSERT_THAT(IsTrue(CheckDetails(TEXT("Dry · no growth tonight"))));
			Tile.AddWater(1, 3);
			ASSERT_THAT(IsTrue(CheckDetails(TEXT("Grows tonight"))));
			Tile.SetContamination(1, 2);
			ASSERT_THAT(IsTrue(CheckDetails(TEXT("No growth tonight"))));
			ASSERT_THAT(IsTrue(CheckDetails(TEXT("1 more watered"))));
			Tile.AdvanceDay(1);
			Tile.AddWater(1, 3);
			ASSERT_THAT(IsTrue(CheckDetails(TEXT("Grows tonight"))));
			Tile.SetContamination(2, 2);
			ASSERT_THAT(IsTrue(CheckDetails(TEXT("Cannot grow at this contamination"))));
		}

		/** Sets the private DisplayName a designer edits on a placed actor, through reflection as the editor does. */
		static void SetDisplayName(AActor& Actor, const FText& Name)
		{
			FTextProperty* Property = FindFProperty<FTextProperty>(Actor.GetClass(), TEXT("DisplayName"));
			check(Property);
			Property->SetPropertyValue_InContainer(&Actor, Name);
		}

		TEST_METHOD(AnEditedNameShowsOnTheCardOfTheBedWellBinAndDispenser)
		{
			AActor* Actors[] = {&Spawner.SpawnActor<AVestigeBed>(), &Spawner.SpawnActor<AFarmWell>(), &Spawner.SpawnActor<AFarmShippingBin>(),
				&Spawner.SpawnActor<AFarmShopDispenser>()};
			const TCHAR* const Defaults[] = {TEXT("Bed"), TEXT("Well"), TEXT("Shipping bin"), TEXT("Seed dispenser")};
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Actors); ++Index)
			{
				AActor& Actor = *Actors[Index];
				FText Name;
				FText Details;
				IVestigeInteractable::Execute_GetTargetCardInfo(&Actor, nullptr, FVestigeInteractionOption(), Name, Details);
				ASSERT_THAT(AreEqual(Name.ToString(), FString(Defaults[Index])));

				SetDisplayName(Actor, FText::FromString(TEXT("Old Faithful")));
				IVestigeInteractable::Execute_GetTargetCardInfo(&Actor, nullptr, FVestigeInteractionOption(), Name, Details);
				ASSERT_THAT(AreEqual(Name.ToString(), FString(TEXT("Old Faithful")), Defaults[Index]));
			}
		}

		TEST_METHOD(PauseRestartsTheFullIdleInterval)
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(HudClass));
			UVestigeHudWidget* Widget = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Widget));
			AVestigeHUD& Hud = Spawner.SpawnActor<AVestigeHUD>();
			Hud.DispatchBeginPlay();
			Hud.SetHudWidgetForTests(Widget);
			Hud.StartIdleForTests({}, {});
			const UTextBlock* IdleDetails = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Widget, TEXT("TargetDetailsText")));
			ASSERT_THAT(IsNotNull(IdleDetails));
			ASSERT_THAT(AreEqual(IdleDetails->GetText().ToString(), FString(TEXT("Face an object or farm tile to see details."))));
			ASSERT_THAT(IsFalse(Hud.GetIdleRotationForTests().IsTimerRunning()));
			Hud.StartIdleForTests({FText::FromString(TEXT("Tip"))}, {FText::FromString(TEXT("Lore"))});
			ASSERT_THAT(IsTrue(Hud.GetIdleRotationForTests().IsTimerRunning()));
			TickTimers(30.f);
			Hud.SetIdlePauseForTests(true);
			ASSERT_THAT(IsFalse(Hud.GetIdleRotationForTests().IsTimerRunning()));
			TickTimers(100.f);
			ASSERT_THAT(AreEqual(IdleDetails->GetText().ToString(), FString(TEXT("Tip"))));
			Hud.SetIdlePauseForTests(false);
			ASSERT_THAT(IsTrue(Hud.GetIdleRotationForTests().IsTimerRunning()));
			TickTimers(44.f);
			ASSERT_THAT(AreEqual(IdleDetails->GetText().ToString(), FString(TEXT("Tip"))));
			TickTimers(2.f);
			ASSERT_THAT(AreEqual(IdleDetails->GetText().ToString(), FString(TEXT("Lore"))));
			// IsTimerRunning answers through the weak owner, so only the timer manager can show the timer is gone.
			const FTimerHandle IdleTimer = Hud.GetIdleRotationForTests().GetTimerForTests();
			ASSERT_THAT(IsTrue(Spawner.GetWorld().GetTimerManager().TimerExists(IdleTimer)));
			Hud.Destroy();
			ASSERT_THAT(IsFalse(Spawner.GetWorld().GetTimerManager().TimerExists(IdleTimer)));
		}

		TEST_METHOD(FocusedInteractionReplacesTheTileAndClearingFocusRestoresIt)
		{
			Spawner.InitializeGameSubsystems();
			AFarmGrid& Grid = Spawner.SpawnActor<AFarmGrid>();
			Grid.DispatchBeginPlay();
			UClass* FarmerClass =
				LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
			ASSERT_THAT(IsNotNull(FarmerClass));
			AVestigePlayerCharacter& Farmer = Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
			Farmer.DispatchBeginPlay();
			Farmer.SetActorLocationAndRotation(FVector(250.f, 50.f, 0.f), FRotator::ZeroRotator);
			UFarmTargetingComponent* Targeting = Farmer.FindComponentByClass<UFarmTargetingComponent>();
			UVestigeInteractionComponent* Interaction = Farmer.FindComponentByClass<UVestigeInteractionComponent>();
			ASSERT_THAT(IsNotNull(Targeting));
			ASSERT_THAT(IsNotNull(Interaction));
			ASSERT_THAT(IsTrue(Targeting->GetTargetTile().IsSet()));
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(HudClass));
			UVestigeHudWidget* Widget = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Widget));
			AVestigeHUD& Hud = Spawner.SpawnActor<AVestigeHUD>();
			Hud.DispatchBeginPlay();
			Hud.SetHudWidgetForTests(Widget);
			Hud.StartIdleForTests({FText::FromString(TEXT("Tip"))}, {FText::FromString(TEXT("Lore"))});
			TickTimers(30.f);
			Hud.FollowPawnForTests(&Farmer);
			ASSERT_THAT(IsFalse(Hud.GetIdleRotationForTests().IsTimerRunning()));
			UTextBlock* Name = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Widget, TEXT("TargetNameText")));
			UTextBlock* Details = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Widget, TEXT("TargetDetailsText")));
			ASSERT_THAT(IsNotNull(Name));
			ASSERT_THAT(IsNotNull(Details));
			const FText TileName = Name->GetText();
			const FText TileDetails = Details->GetText();
			ASSERT_THAT(IsFalse(TileName.IsEmpty()));

			AVestigeBed& Bed = Spawner.SpawnActor<AVestigeBed>();
			Bed.SetActorLocation(FVector(1000.f, 50.f, 0.f));
			FText BedName;
			FText BedDetails;
			IVestigeInteractable::Execute_GetTargetCardInfo(&Bed, &Farmer, FVestigeInteractionOption(), BedName, BedDetails);
			ASSERT_THAT(AreEqual(BedName.ToString(), FString(TEXT("Bed"))));
			ASSERT_THAT(IsTrue(BedDetails.IsEmpty(), *BedDetails.ToString()));
			AVestigeTestInteractable& Offered = Spawner.SpawnActor<AVestigeTestInteractable>();
			Offered.SetActorLocation(FVector(330.f, 50.f, 0.f));
			Offered.DescribeOptions();
			Offered.Offer(FText::FromString(TEXT("Bed")), TEXT("Sleep until morning."));
			Interaction->Scan();
			ASSERT_THAT(IsTrue(Interaction->GetFocusedActor() == &Offered));
			ASSERT_THAT(AreEqual(Name->GetText().ToString(), FString(TEXT("Bed"))));
			ASSERT_THAT(AreEqual(Details->GetText().ToString(), FString(TEXT("Sleep until morning."))));

			Offered.SetActorLocation(FVector(1000.f, 50.f, 0.f));
			AVestigeTestInteractable& Unknown = Spawner.SpawnActor<AVestigeTestInteractable>();
			Unknown.SetActorLocation(FVector(290.f, 50.f, 0.f));
			Unknown.Offer(FText::FromString(TEXT("Use")), TEXT("Use"));
			Interaction->Scan();
			ASSERT_THAT(IsTrue(Interaction->GetFocusedActor() == &Unknown));
			ASSERT_THAT(IsFalse(Details->GetText().EqualTo(TileDetails)));
			ASSERT_THAT(AreEqual(Details->GetText().ToString(), FString(TEXT("Target details unavailable."))));
			ASSERT_THAT(IsFalse(Interaction->GetFocusedOption().Action.IsNone()));
			Unknown.DescribeOptions();
			Unknown.ClearOffers();
			Unknown.Offer(FText::FromString(TEXT("Open")), TEXT("Opens"));
			Interaction->Scan();
			ASSERT_THAT(IsTrue(Interaction->GetFocusedActor() == &Unknown));
			ASSERT_THAT(AreEqual(Name->GetText().ToString(), FString(TEXT("Open"))));
			ASSERT_THAT(AreEqual(Details->GetText().ToString(), FString(TEXT("Opens"))));
			Unknown.ClearOffers();
			Unknown.Offer(FText::FromString(TEXT("Close")), TEXT("Closes"));
			Interaction->Scan();
			ASSERT_THAT(AreEqual(Name->GetText().ToString(), FString(TEXT("Close"))));
			ASSERT_THAT(AreEqual(Details->GetText().ToString(), FString(TEXT("Closes"))));

			Unknown.SetActorLocation(FVector(1000.f, 50.f, 0.f));
			Interaction->Scan();
			ASSERT_THAT(IsNull(Interaction->GetFocusedActor()));
			ASSERT_THAT(IsTrue(Name->GetText().EqualTo(TileName)));
			ASSERT_THAT(IsTrue(Details->GetText().EqualTo(TileDetails)));
			Farmer.SetActorLocation(FVector(-500.f, -500.f, 0.f));
			ASSERT_THAT(IsTrue(Hud.GetIdleRotationForTests().IsTimerRunning()));
			ASSERT_THAT(AreEqual(Details->GetText().ToString(), FString(TEXT("Tip"))));
			TickTimers(44.f);
			ASSERT_THAT(AreEqual(Details->GetText().ToString(), FString(TEXT("Tip"))));
			TickTimers(2.f);
			ASSERT_THAT(AreEqual(Details->GetText().ToString(), FString(TEXT("Lore"))));
			Hud.FollowPawnForTests(nullptr);
			ASSERT_THAT(IsFalse(Interaction->OnFocusChanged.IsBoundToObject(&Hud)));
			ASSERT_THAT(IsFalse(Targeting->OnTargetTileChanged.IsBoundToObject(&Hud)));
		}

		TEST_METHOD(TheMeterFollowsTheAimedCrop)
		{
			Spawner.InitializeGameSubsystems();
			AFarmGrid& Grid = Spawner.SpawnActor<AFarmGrid>();
			Grid.DispatchBeginPlay();
			UClass* FarmerClass =
				LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
			ASSERT_THAT(IsNotNull(FarmerClass));
			AVestigePlayerCharacter& Farmer = Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
			Farmer.DispatchBeginPlay();
			Farmer.SetActorLocationAndRotation(FVector(250.f, 50.f, 0.f), FRotator::ZeroRotator);
			UFarmTargetingComponent* Targeting = Farmer.FindComponentByClass<UFarmTargetingComponent>();
			UVestigeInteractionComponent* Interaction = Farmer.FindComponentByClass<UVestigeInteractionComponent>();
			ASSERT_THAT(IsNotNull(Targeting));
			ASSERT_THAT(IsNotNull(Interaction));
			ASSERT_THAT(IsTrue(Targeting->GetTargetTile().IsSet()));
			UFarmField* Field = Grid.GetField();
			ASSERT_THAT(IsNotNull(Field));
			const FIntPoint Aimed = Targeting->GetTargetTile().GetValue();
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(HudClass));
			UVestigeHudWidget* Widget = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Widget));
			AVestigeHUD& Hud = Spawner.SpawnActor<AVestigeHUD>();
			Hud.DispatchBeginPlay();
			Hud.SetHudWidgetForTests(Widget);
			Hud.FollowPawnForTests(&Farmer);
			UVestigeGrowthMeterWidget* Meter =
				Cast<UVestigeGrowthMeterWidget>(VestigeTestTargetCard::FindPart(Widget, TEXT("GrowthMeter")));
			ASSERT_THAT(IsNotNull(Meter));
			const auto IsMeterShown = [Meter]()
			{
				return Meter->GetVisibility() != ESlateVisibility::Collapsed;
			};
			const auto SegmentBrush = [Meter](int32 Index)
			{
				const UHorizontalBox* Row = Cast<UHorizontalBox>(Meter->GetWidgetFromName(TEXT("SegmentRow")));
				const UImage* Segment = Row ? Cast<UImage>(Row->GetChildAt(Index)) : nullptr;
				return Segment ? Segment->GetBrush().TintColor.GetSpecifiedColor() : FLinearColor::Transparent;
			};
			const auto CountShown = [Meter]()
			{
				const UHorizontalBox* Row = Cast<UHorizontalBox>(Meter->GetWidgetFromName(TEXT("SegmentRow")));
				int32 Shown = 0;
				for (int32 Index = 0; Row && Index < Row->GetChildrenCount(); ++Index)
				{
					Shown += Row->GetChildAt(Index)->GetVisibility() != ESlateVisibility::Collapsed ? 1 : 0;
				}
				return Shown;
			};

			// Bare soil has no meter.
			ASSERT_THAT(IsFalse(IsMeterShown()));
			// Planting through the field fires its event, so the card shows one segment per growth day, all empty.
			constexpr int32 DaysToMature = 2;
			UFarmCropData* Crop = NewObject<UFarmCropData>();
			Crop->SetDaysToMatureForTests(DaysToMature);
			ASSERT_THAT(IsTrue(Field->Till(Aimed)));
			ASSERT_THAT(IsTrue(Field->Plant(Aimed, Crop)));
			ASSERT_THAT(IsTrue(IsMeterShown()));
			ASSERT_THAT(AreEqual(CountShown(), DaysToMature));
			const FLinearColor EmptyLook = SegmentBrush(0);
			// Growing it to ripe through the field fills every segment.
			for (int32 Night = 1; Night <= 4 && !Field->GetTile(Aimed)->IsRipe(); ++Night)
			{
				ASSERT_THAT(IsTrue(Field->Water(Aimed)));
				Field->AdvanceDay(Night, 0);
			}
			ASSERT_THAT(IsTrue(Field->GetTile(Aimed)->IsRipe()));
			ASSERT_THAT(IsTrue(IsMeterShown()));
			ASSERT_THAT(AreEqual(CountShown(), DaysToMature));
			ASSERT_THAT(IsTrue(SegmentBrush(0) != EmptyLook));
			ASSERT_THAT(IsTrue(SegmentBrush(0) == SegmentBrush(DaysToMature - 1)));

			// An interactable in focus replaces the tile on the card, and the crop's meter goes with it.
			AVestigeTestInteractable& Offered = Spawner.SpawnActor<AVestigeTestInteractable>();
			Offered.SetActorLocation(FVector(330.f, 50.f, 0.f));
			Offered.DescribeOptions();
			Offered.Offer(FText::FromString(TEXT("Bed")), TEXT("Sleep until morning."));
			Interaction->Scan();
			ASSERT_THAT(IsTrue(Interaction->GetFocusedActor() == &Offered));
			ASSERT_THAT(IsFalse(IsMeterShown()));
			// Clearing the focus brings the tile, and its meter, back.
			Offered.ClearOffers();
			Interaction->Scan();
			ASSERT_THAT(IsTrue(Interaction->GetFocusedActor() != &Offered));
			ASSERT_THAT(IsTrue(IsMeterShown()));
			ASSERT_THAT(AreEqual(CountShown(), DaysToMature));
			// Harvesting leaves bare soil, and the meter goes.
			ASSERT_THAT(IsTrue(Field->Harvest(Aimed)));
			ASSERT_THAT(IsFalse(IsMeterShown()));
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
