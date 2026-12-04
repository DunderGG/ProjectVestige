// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Components/ActorTestSpawner.h"
#include "Content/FarmCropData.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "Farming/FarmWateringCan.h"
#include "Farming/FarmWaterQuality.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "UI/VestigeItemTexts.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeItemTextsTests
{
	/** The texts that name an item in a slot: the hotbar's label and the bag screen's detail. */
	TEST_CLASS(ItemTexts, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeContentCatalog* Catalog = nullptr;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
		}

		/** A crop that takes Days to ripen. */
		UFarmCropData& MakeCrop(int32 Days)
		{
			UFarmCropData& Crop = Spawner.SpawnObject<UFarmCropData>();
			Crop.SetDaysToMatureForTests(Days);
			return Crop;
		}

		/** An inventory of the player's size holding the real items of the given content IDs, one per slot from slot 0. */
		UVestigeInventoryComponent& MakeInventoryOf(TConstArrayView<const TCHAR*> ContentIds)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			UVestigeInventoryComponent* Inventory = NewObject<UVestigeInventoryComponent>(&Owner);
			Inventory->ResetForTests(27);
			for (const TCHAR* ContentId : ContentIds)
			{
				verify(Inventory->AddItem(FPrimaryAssetId(UVestigeItemData::AssetType, ContentId), 1));
			}
			return *Inventory;
		}

		TEST_METHOD(SeedsInHandShowTheirDaysToRipen)
		{
			const FText Seeds = FText::FromString(TEXT("Cabbage Seeds"));

			ASSERT_THAT(AreEqual(
				VestigeItemTexts::FormatItemLabel(Seeds, &MakeCrop(10)).ToString(), FString(TEXT("Cabbage Seeds (10 days to ripen)"))));
		}

		TEST_METHOD(ASeedOfOneDayShowsOneDay)
		{
			const FText Seeds = FText::FromString(TEXT("Radish Seeds"));

			ASSERT_THAT(
				AreEqual(VestigeItemTexts::FormatItemLabel(Seeds, &MakeCrop(1)).ToString(), FString(TEXT("Radish Seeds (1 day to ripen)"))));
		}

		TEST_METHOD(OtherItemsInHandShowTheirNameOnly)
		{
			const FText Hoe = FText::FromString(TEXT("Hoe"));

			ASSERT_THAT(AreEqual(VestigeItemTexts::FormatItemLabel(Hoe, nullptr).ToString(), FString(TEXT("Hoe"))));
		}

		TEST_METHOD(TheCanInHandShowsItsWater)
		{
			const FText Can = FText::FromString(TEXT("Watering Can"));

			ASSERT_THAT(AreEqual(VestigeItemTexts::FormatItemLabel(Can, nullptr, 5, 8).ToString(), FString(TEXT("Watering Can (5/8)"))));
			ASSERT_THAT(AreEqual(VestigeItemTexts::FormatItemLabel(Can, nullptr, 0, 8).ToString(), FString(TEXT("Watering Can (0/8)"))));
		}

		TEST_METHOD(TheDetailShowsTheCountFromTwo)
		{
			const FText Seeds = FText::FromString(TEXT("Turnip Seeds"));

			ASSERT_THAT(AreEqual(VestigeItemTexts::FormatItemDetail(Seeds, 9).ToString(), FString(TEXT("Turnip Seeds ×9"))));
			ASSERT_THAT(AreEqual(VestigeItemTexts::FormatItemDetail(Seeds, 2).ToString(), FString(TEXT("Turnip Seeds ×2"))));
			// One item, or a count that makes no sense, is the label alone.
			ASSERT_THAT(AreEqual(VestigeItemTexts::FormatItemDetail(Seeds, 1).ToString(), FString(TEXT("Turnip Seeds"))));
			ASSERT_THAT(AreEqual(VestigeItemTexts::FormatItemDetail(Seeds, 0).ToString(), FString(TEXT("Turnip Seeds"))));
		}

		TEST_METHOD(AnEmptyOrMissingSlotHasNoLabel)
		{
			const UVestigeInventoryComponent& Inventory = MakeInventoryOf({TEXT("Base.Hoe")});

			ASSERT_THAT(IsTrue(VestigeItemTexts::MakeSlotLabel(Inventory, 5, Catalog).IsEmpty()));
			ASSERT_THAT(IsTrue(VestigeItemTexts::MakeSlotLabel(Inventory, -1, Catalog).IsEmpty()));
			ASSERT_THAT(IsTrue(VestigeItemTexts::MakeSlotLabel(Inventory, 99, Catalog).IsEmpty()));
		}

		TEST_METHOD(ASlotsLabelNamesItsItemAndTheDaysOfItsSeed)
		{
			const UVestigeInventoryComponent& Inventory = MakeInventoryOf({TEXT("Base.Hoe"), TEXT("Base.TurnipSeeds")});

			ASSERT_THAT(AreEqual(VestigeItemTexts::MakeSlotLabel(Inventory, 0, Catalog).ToString(), FString(TEXT("Hoe"))));
			const FString Seeds = VestigeItemTexts::MakeSlotLabel(Inventory, 1, Catalog).ToString();
			ASSERT_THAT(IsTrue(Seeds.StartsWith(TEXT("Turnip Seeds ("))));
			ASSERT_THAT(IsTrue(Seeds.EndsWith(TEXT(" to ripen)"))));
			// Without a catalogue the crop is unknown, so the name stands alone.
			ASSERT_THAT(AreEqual(VestigeItemTexts::MakeSlotLabel(Inventory, 1, nullptr).ToString(), FString(TEXT("Turnip Seeds"))));
		}

		TEST_METHOD(TheCansLabelFollowsItsWaterInTheSlot)
		{
			UVestigeInventoryComponent& Inventory = MakeInventoryOf({TEXT("Base.WateringCan")});

			// A fresh can is full.
			const FString Fresh = VestigeItemTexts::MakeSlotLabel(Inventory, 0, Catalog).ToString();
			ASSERT_THAT(IsTrue(Fresh.StartsWith(TEXT("Watering Can ("))));

			ASSERT_THAT(IsTrue(Inventory.SetSlotStat(0, VestigeGameplayTags::ItemStat_Water_Clean, 3)));

			const FString Used = VestigeItemTexts::MakeSlotLabel(Inventory, 0, Catalog).ToString();
			ASSERT_THAT(IsTrue(Used.StartsWith(TEXT("Watering Can (3/"))));
		}

		TEST_METHOD(TheCansLabelNamesDirtyWaterUntilItIsGone)
		{
			UVestigeInventoryComponent& Inventory = MakeInventoryOf({TEXT("Base.WateringCan")});
			ASSERT_THAT(IsTrue(Inventory.SetSlotStat(0, VestigeGameplayTags::ItemStat_Water_Clean, 0)));
			ASSERT_THAT(IsTrue(FarmWateringCan::Fill(Inventory, 0, 1, EFarmWaterQuality::Dirty) == 1));
			ASSERT_THAT(IsTrue(VestigeItemTexts::MakeSlotLabel(Inventory, 0, Catalog).ToString() == TEXT("Watering Can (1/8, dirty)")));

			ASSERT_THAT(IsTrue(FarmWateringCan::Pour(Inventory, 0)));

			ASSERT_THAT(IsTrue(VestigeItemTexts::MakeSlotLabel(Inventory, 0, Catalog).ToString() == TEXT("Watering Can (0/8)")));
		}
	};
}

#endif
