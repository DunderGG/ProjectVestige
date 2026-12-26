// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "Content/FarmCropData.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "Farming/FarmTileState.h"
#include "Interaction/VestigeInteractable.h"
#include "Tests/VestigeTestInteractable.h"
#include "UI/VestigeTargetCardPresenter.h"
#include "UI/VestigeTargetCardView.h"

namespace VestigeTargetCardPresenterTests
{
	TEST_CLASS(TargetCardPresenter, "Vestige")
	{
		FActorTestSpawner Spawner;

		TEST_METHOD(AnInteractableDescribesItself)
		{
			AVestigeTestInteractable& Offered = Spawner.SpawnActor<AVestigeTestInteractable>();
			Offered.DescribeOptions();
			FVestigeInteractionOption Option;
			Option.Text = FText::FromString(TEXT("Open"));
			Option.Action = TEXT("Shut");
			FVestigeTargetCardTarget Target;
			Target.Focus = &Offered;
			Target.Option = &Option;
			const TOptional<FVestigeTargetCardView> View = FVestigeTargetCardPresenter().Present(Target);
			ASSERT_THAT(IsTrue(View.IsSet()));
			ASSERT_THAT(AreEqual(View->Name.ToString(), FString(TEXT("Open"))));
			ASSERT_THAT(AreEqual(View->Details.ToString(), FString(TEXT("Shut"))));
		}

		TEST_METHOD(ANamelessInteractableIsUnavailable)
		{
			AVestigeTestInteractable& Offered = Spawner.SpawnActor<AVestigeTestInteractable>();
			FVestigeInteractionOption Option;
			Option.Text = FText::FromString(TEXT("Use"));
			FVestigeTargetCardTarget Target;
			Target.Focus = &Offered;
			Target.Option = &Option;
			const TOptional<FVestigeTargetCardView> View = FVestigeTargetCardPresenter().Present(Target);
			ASSERT_THAT(IsTrue(View.IsSet()));
			ASSERT_THAT(IsTrue(View->Name.IsEmpty()));
			ASSERT_THAT(AreEqual(View->Details.ToString(), FString(TEXT("Target details unavailable."))));
		}

		TEST_METHOD(DetailsThatRepeatThePromptAreDropped)
		{
			AVestigeTestInteractable& Offered = Spawner.SpawnActor<AVestigeTestInteractable>();
			Offered.DescribeOptions();
			FVestigeInteractionOption Option;
			Option.Text = FText::FromString(TEXT("Open"));
			Option.Action = TEXT("Open");
			FVestigeTargetCardTarget Target;
			Target.Focus = &Offered;
			Target.Option = &Option;
			const TOptional<FVestigeTargetCardView> View = FVestigeTargetCardPresenter().Present(Target);
			ASSERT_THAT(IsTrue(View.IsSet()));
			ASSERT_THAT(AreEqual(View->Name.ToString(), FString(TEXT("Open"))));
			ASSERT_THAT(IsTrue(View->Details.IsEmpty(), *View->Details.ToString()));
		}

		TEST_METHOD(EmptyDetailsStayEmptyForTheCardToFill)
		{
			AVestigeTestInteractable& Offered = Spawner.SpawnActor<AVestigeTestInteractable>();
			Offered.DescribeNameOnly();
			FVestigeInteractionOption Option;
			Option.Text = FText::FromString(TEXT("Open"));
			FVestigeTargetCardTarget Target;
			Target.Focus = &Offered;
			Target.Option = &Option;
			const TOptional<FVestigeTargetCardView> View = FVestigeTargetCardPresenter().Present(Target);
			ASSERT_THAT(IsTrue(View.IsSet()));
			ASSERT_THAT(AreEqual(View->Name.ToString(), FString(TEXT("Open"))));
			ASSERT_THAT(IsTrue(View->Details.IsEmpty(), *View->Details.ToString()));
			// The card's filler steps aside for the prompt only when the option has a text for one.
			ASSERT_THAT(IsTrue(View->bOffersAction));
			Option.Text = FText::GetEmpty();
			ASSERT_THAT(IsFalse(FVestigeTargetCardPresenter().Present(Target)->bOffersAction));
		}

		TEST_METHOD(TheFocusedGridShowsItsTile)
		{
			AVestigeTestInteractable& Grid = Spawner.SpawnActor<AVestigeTestInteractable>();
			FFarmTileState Tile;
			FVestigeTargetCardTarget Target;
			Target.Focus = &Grid;
			Target.Tile = &Tile;
			Target.bFocusIsGrid = true;
			const TOptional<FVestigeTargetCardView> View = FVestigeTargetCardPresenter().Present(Target);
			ASSERT_THAT(IsTrue(View.IsSet()));
			ASSERT_THAT(AreEqual(View->Name.ToString(), FString(TEXT("Grass"))));
			ASSERT_THAT(IsFalse(View->bOffersAction));

			FVestigeInteractionOption Option;
			Option.Text = FText::FromString(TEXT("Harvest"));
			Target.Option = &Option;
			ASSERT_THAT(IsTrue(FVestigeTargetCardPresenter().Present(Target)->bOffersAction));
			// The same tile only aimed at, with nothing focused: F would do nothing.
			Target.Focus = nullptr;
			Target.bFocusIsGrid = false;
			ASSERT_THAT(IsFalse(FVestigeTargetCardPresenter().Present(Target)->bOffersAction));
		}

		TEST_METHOD(TheFocusedGridWithoutATileIsAPlainFarmTile)
		{
			AVestigeTestInteractable& Grid = Spawner.SpawnActor<AVestigeTestInteractable>();
			FVestigeTargetCardTarget Target;
			Target.Focus = &Grid;
			Target.bFocusIsGrid = true;
			const TOptional<FVestigeTargetCardView> View = FVestigeTargetCardPresenter().Present(Target);
			ASSERT_THAT(IsTrue(View.IsSet()));
			ASSERT_THAT(AreEqual(View->Name.ToString(), FString(TEXT("Farm tile"))));
			ASSERT_THAT(IsTrue(View->Details.IsEmpty()));
		}

		/** A focused interactable's picture is the item its option is about. */
		TEST_METHOD(AnOptionsItemIsTheCardsPicture)
		{
			Spawner.InitializeGameSubsystems();
			UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(TEXT("Test.Offered"));
			Catalog->AddForTests(Item);
			AVestigeTestInteractable& Offered = Spawner.SpawnActor<AVestigeTestInteractable>();
			FVestigeInteractionOption Option;
			Option.ItemId = Item.GetPrimaryAssetId();
			FVestigeTargetCardTarget Target;
			Target.Focus = &Offered;
			Target.Option = &Option;
			Target.Catalog = Catalog;
			const auto Picture = [&Target]()
			{
				return FVestigeTargetCardPresenter().Present(Target)->PictureItem.Get();
			};

			ASSERT_THAT(IsTrue(Picture() == &Item));
			// No item, an unknown one or no catalogue: no picture.
			Target.Catalog = nullptr;
			ASSERT_THAT(IsNull(Picture()));
			Target.Catalog = Catalog;
			Option.ItemId = FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Gone.Item"));
			ASSERT_THAT(IsNull(Picture()));
			Option.ItemId = FPrimaryAssetId();
			ASSERT_THAT(IsNull(Picture()));
		}

		TEST_METHOD(NothingTargetedGivesNoView)
		{
			ASSERT_THAT(IsFalse(FVestigeTargetCardPresenter().Present(FVestigeTargetCardTarget()).IsSet()));
		}
	};

	/** What a tile puts on the card: the picture's item, the note, the contamination and the state. */
	TEST_CLASS(TargetCardPresenterTile, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeContentCatalog* Catalog = nullptr;
		UFarmCropData* Crop = nullptr;

		static inline const FPrimaryAssetId PlainId = FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Test.Plain"));
		static inline const FPrimaryAssetId MutatedId = FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Test.Mutated"));

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			MakeItem(PlainId.PrimaryAssetName);
			MakeItem(MutatedId.PrimaryAssetName);
			Crop = &Spawner.SpawnObject<UFarmCropData>();
			Crop->SetContentIdForTests(TEXT("Test.Crop"));
			Crop->SetDaysToMatureForTests(1);
			Crop->SetHarvestItemIdForTests(PlainId);
			Crop->SetMutationForTests(MutatedId, TSoftObjectPtr<UStaticMesh>());
		}

		void MakeItem(FName ContentId)
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(ContentId);
			Catalog->AddForTests(Item);
		}

		/** A tile with Crop planted, and ripe when bRipe. */
		FFarmTileState MakeTile(bool bRipe) const
		{
			FFarmTileState Tile;
			Tile.Till();
			Tile.Plant(Crop);
			if (bRipe)
			{
				Tile.AddWater(1, 3);
				Tile.AdvanceDay(1);
			}
			return Tile;
		}

		FVestigeTargetCardView Show(const FFarmTileState& Tile) const
		{
			FVestigeTargetCardView View;
			FVestigeTargetCardPresenter::FormatTile(Tile, View, Catalog);
			return View;
		}

		TEST_METHOD(AGrowingCropShowsItsHarvestIconEvenIfItWillMutate)
		{
			const FFarmTileState Tile = MakeTile(false);
			ASSERT_THAT(IsFalse(Tile.IsRipe()));
			const FVestigeTargetCardView View = Show(Tile);
			ASSERT_THAT(IsTrue(View.PictureItem.Get() == Catalog->Find<UVestigeItemData>(PlainId)));
		}

		TEST_METHOD(ARipeCropShowsItsHarvestIcon)
		{
			const FFarmTileState Tile = MakeTile(true);
			ASSERT_THAT(IsTrue(Tile.IsRipe()));
			const FVestigeTargetCardView View = Show(Tile);
			ASSERT_THAT(IsTrue(View.PictureItem.Get() == Catalog->Find<UVestigeItemData>(PlainId)));
			ASSERT_THAT(AreEqual(View.Details.ToString(), FString(TEXT("Ready to harvest"))));
			ASSERT_THAT(IsTrue(View.GrowthDays == View.GrowthDaysToMature));
		}

		TEST_METHOD(AMutatedRipeCropShowsTheMutatedIcon)
		{
			FFarmTileState Tile = MakeTile(true);
			ASSERT_THAT(IsTrue(Tile.Mutate()));
			const FVestigeTargetCardView View = Show(Tile);
			ASSERT_THAT(IsTrue(View.PictureItem.Get() == Catalog->Find<UVestigeItemData>(MutatedId)));
		}

		TEST_METHOD(AHarvestItemTheCatalogDoesNotKnowShowsNoPicture)
		{
			Crop->SetHarvestItemIdForTests(FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Test.Unknown")));
			const FFarmTileState Tile = MakeTile(false);
			ASSERT_THAT(IsFalse(Show(Tile).PictureItem.IsValid()));
			FVestigeTargetCardView NoCatalog;
			FVestigeTargetCardPresenter::FormatTile(Tile, NoCatalog, nullptr);
			ASSERT_THAT(IsFalse(NoCatalog.PictureItem.IsValid()));
		}

		TEST_METHOD(AWitheredCropShowsNoPicture)
		{
			FFarmTileState Tile = MakeTile(false);
			ASSERT_THAT(IsTrue(Tile.Wither()));
			const FVestigeTargetCardView View = Show(Tile);
			ASSERT_THAT(AreEqual(View.Details.ToString(), FString(TEXT("Withered"))));
			ASSERT_THAT(IsFalse(View.PictureItem.IsValid()));
		}

		TEST_METHOD(ABareTilesWaterIsTheNoteAndColoursIt)
		{
			FFarmTileState Tile;
			Tile.Till();
			FVestigeTargetCardView View = Show(Tile);
			ASSERT_THAT(AreEqual(View.Name.ToString(), FString(TEXT("Tilled soil"))));
			ASSERT_THAT(AreEqual(View.Note.ToString(), FString(TEXT("Dry"))));
			ASSERT_THAT(IsFalse(View.bWatered));
			ASSERT_THAT(IsTrue(View.Details.IsEmpty()));
			Tile.AddWater(2, 3);
			View = Show(Tile);
			ASSERT_THAT(AreEqual(View.Note.ToString(), FString(TEXT("Water 2"))));
			ASSERT_THAT(IsTrue(View.bWatered));
			ASSERT_THAT(IsFalse(View.PictureItem.IsValid()));
		}

		/** The note on a watered tile at Level whose crop takes these watered nights per growth day. */
		FString PartialNote(const TArray<int32>& Cadences, int32 Level)
		{
			UFarmCropData& Slow = Spawner.SpawnObject<UFarmCropData>();
			Slow.SetDaysToMatureForTests(2);
			Slow.SetContaminationResponseForTests(Cadences, 0, 0);
			FFarmTileState Tile;
			Tile.Till();
			Tile.Plant(&Slow);
			Tile.SetContamination(Level, 2);
			Tile.AddWater(1, 3);
			return Show(Tile).Note.ToString();
		}

		TEST_METHOD(ASlowedCropOnContaminatedSoilSaysContaminationSlowsIt)
		{
			ASSERT_THAT(AreEqual(PartialNote({1, 2, 0}, 1), FString(TEXT("Slowed by contamination · 1 more watered night"))));
			ASSERT_THAT(AreEqual(PartialNote({1, 3, 0}, 1), FString(TEXT("Slowed by contamination · 2 more watered nights"))));
			ASSERT_THAT(AreEqual(PartialNote({1, 2, 3}, 2), FString(TEXT("Slowed by contamination · 2 more watered nights"))));
		}

		TEST_METHOD(ASlowCropOnCleanSoilDoesNotBlameContamination)
		{
			ASSERT_THAT(AreEqual(PartialNote({2, 2, 0}, 0), FString(TEXT("No growth tonight · 1 more watered night"))));
			ASSERT_THAT(AreEqual(PartialNote({3, 3, 0}, 0), FString(TEXT("No growth tonight · 2 more watered nights"))));
		}

		TEST_METHOD(ACropNoSlowerThanOnCleanSoilKeepsTheCleanNote)
		{
			ASSERT_THAT(AreEqual(PartialNote({2, 2, 0}, 1), FString(TEXT("No growth tonight · 1 more watered night"))));
			ASSERT_THAT(AreEqual(PartialNote({3, 3, 3}, 2), FString(TEXT("No growth tonight · 2 more watered nights"))));
		}

		TEST_METHOD(OnlyAWaterNoteTakesTheWaterColour)
		{
			UFarmCropData& Thirsty = Spawner.SpawnObject<UFarmCropData>();
			Thirsty.SetDaysToMatureForTests(2);
			Thirsty.SetContaminationResponseForTests({1, 2, 0}, 0, 0);
			FFarmTileState Tile;
			Tile.Till();
			Tile.Plant(&Thirsty);
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::Dry));
			ASSERT_THAT(IsFalse(Show(Tile).bWatered));

			Tile.AddWater(1, 3);
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::Grows));
			ASSERT_THAT(IsTrue(Show(Tile).bWatered));

			Tile.SetContamination(1, 2);
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::Partial));
			ASSERT_THAT(IsFalse(Show(Tile).bWatered));

			Tile.AddWater(1, 3);
			Tile.SetContamination(2, 2);
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::Blocked));
			ASSERT_THAT(IsFalse(Show(Tile).bWatered));
		}

		TEST_METHOD(ACleanTileCarriesNoContaminationAndADirtyOneItsLevel)
		{
			FFarmTileState Tile;
			Tile.Till();
			ASSERT_THAT(IsTrue(Show(Tile).Contamination == 0));
			Tile.SetContamination(2, 2);
			ASSERT_THAT(IsTrue(Show(Tile).Contamination == 2));
		}
	};
}

#endif
