// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "Content/FarmCropData.h"
#include "Content/FarmSeedFragment.h"
#include "Content/FarmWaterContainerFragment.h"
#include "Content/VestigeItemData.h"
#include "Content/VestigeShopData.h"
#include "Content/VestigeToolData.h"
#include "Content/VestigeToolFragment.h"
#include "CQTest.h"
#include "Engine/AssetManager.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeItemDataTests
{
	TEST_CLASS(Item, "Vestige")
	{
		FActorTestSpawner Spawner;

		// Members, not globals: the asset types are statics of other files, which may not be initialized yet when this file's
		// globals are.
		const FPrimaryAssetId TurnipCropId{UFarmCropData::AssetType, TEXT("Base.Turnip")};
		const FPrimaryAssetId TurnipItemId{UVestigeItemData::AssetType, TEXT("Base.Turnip")};
		const FPrimaryAssetId TurnipSeedsItemId{UVestigeItemData::AssetType, TEXT("Base.TurnipSeeds")};

		UVestigeItemData& MakeItem()
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(TEXT("Test.Item"));
			return Item;
		}

		UFarmSeedFragment& AddSeedFragment(UVestigeItemData& Item, const FPrimaryAssetId& CropId)
		{
			UFarmSeedFragment& Seed = Spawner.SpawnObject<UFarmSeedFragment>();
			Seed.SetCropIdForTests(CropId);
			Item.AddFragmentForTests(&Seed);
			return Seed;
		}

		/** Loads a real content asset. Synchronous loading is fine in a test. */
		template <typename T> const T* LoadContent(const FPrimaryAssetId& Id)
		{
			return Cast<T>(UAssetManager::Get().GetPrimaryAssetPath(Id).TryLoad());
		}

		TEST_METHOD(FindFragmentReturnsTheFragmentOfThatClass)
		{
			UVestigeItemData& Item = MakeItem();
			const UFarmSeedFragment& Seed = AddSeedFragment(Item, TurnipCropId);

			ASSERT_THAT(IsTrue(Item.FindFragment<UFarmSeedFragment>() == &Seed));
			ASSERT_THAT(IsTrue(Item.FindFragmentByClass(UVestigeItemFragment::StaticClass()) == &Seed));
		}

		TEST_METHOD(FindFragmentReturnsNullWhenTheItemHasNone)
		{
			const UVestigeItemData& Item = MakeItem();

			ASSERT_THAT(IsNull(Item.FindFragment<UFarmSeedFragment>()));
			ASSERT_THAT(IsNull(Item.FindFragmentByClass(nullptr)));
		}

		TEST_METHOD(TheWateringCanHoldsEightWaterings)
		{
			const UVestigeItemData* Can =
				LoadContent<UVestigeItemData>(FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Base.WateringCan")));
			ASSERT_THAT(IsNotNull(Can));

			const UFarmWaterContainerFragment* Container = Can->FindFragment<UFarmWaterContainerFragment>();
			ASSERT_THAT(IsNotNull(Container));
			ASSERT_THAT(IsTrue(Container->GetCapacity() == 8));
			ASSERT_THAT(IsTrue(Can->GetMaxStackSize() == 1));
		}

		TEST_METHOD(TheTurnipSeedsPlantTheTurnip)
		{
			const UVestigeItemData* Seeds = LoadContent<UVestigeItemData>(TurnipSeedsItemId);
			ASSERT_THAT(IsNotNull(Seeds));

			const UFarmSeedFragment* Seed = Seeds->FindFragment<UFarmSeedFragment>();
			ASSERT_THAT(IsNotNull(Seed));
			ASSERT_THAT(IsTrue(Seed->GetCropId() == TurnipCropId));
		}

		TEST_METHOD(TheTurnipCropYieldsTheTurnipItem)
		{
			const UFarmCropData* Crop = LoadContent<UFarmCropData>(TurnipCropId);
			ASSERT_THAT(IsNotNull(Crop));
			ASSERT_THAT(IsTrue(Crop->GetHarvestItemId() == TurnipItemId));

			const UVestigeItemData* Turnip = LoadContent<UVestigeItemData>(TurnipItemId);
			ASSERT_THAT(IsNotNull(Turnip));
			ASSERT_THAT(IsNull(Turnip->FindFragment<UFarmSeedFragment>()));
		}

		TEST_METHOD(TheHarvestsSellAtTheirPrices)
		{
			// The slice's prices (GameDesign.md, section 6), which the season budget rests on.
			const TPair<const TCHAR*, int32> Prices[] = {{TEXT("Base.Turnip"), 25}, {TEXT("Base.Potato"), 18}, {TEXT("Base.Cabbage"), 110}};
			for (const TPair<const TCHAR*, int32>& Price : Prices)
			{
				const UVestigeItemData* Item = LoadContent<UVestigeItemData>(FPrimaryAssetId(UVestigeItemData::AssetType, Price.Key));
				ASSERT_THAT(IsNotNull(Item, Price.Key));
				ASSERT_THAT(AreEqual(Item->GetSellPrice(), Price.Value));
				ASSERT_THAT(IsTrue(Item->CanBeSold(), Price.Key));
			}
		}

		TEST_METHOD(SeedsAndToolsDontSell)
		{
			const TCHAR* const Names[] = {
				TEXT("Base.TurnipSeeds"), TEXT("Base.PotatoSeeds"), TEXT("Base.CabbageSeeds"), TEXT("Base.Hoe"), TEXT("Base.WateringCan")};
			for (const TCHAR* Name : Names)
			{
				const UVestigeItemData* Item = LoadContent<UVestigeItemData>(FPrimaryAssetId(UVestigeItemData::AssetType, Name));
				ASSERT_THAT(IsNotNull(Item, Name));
				ASSERT_THAT(AreEqual(Item->GetSellPrice(), 0));
				ASSERT_THAT(IsFalse(Item->CanBeSold(), Name));
			}
		}

		TEST_METHOD(AnItemWithoutAPriceCantBeSold)
		{
			// A new item has no price, and 0 means "not for sale", never "sell at a default".
			ASSERT_THAT(IsFalse(MakeItem().CanBeSold()));
		}

		TEST_METHOD(ABasicCropSellsForAtLeastTwiceItsSeedPrice)
		{
			// The rule in GameDesign.md counts revenue per seed planted at the farm shop's current price.
			const UVestigeShopData* Shop =
				LoadContent<UVestigeShopData>(FPrimaryAssetId(UVestigeShopData::AssetType, TEXT("Base.FarmShop")));
			ASSERT_THAT(IsNotNull(Shop));
			for (const TCHAR* Name : {TEXT("Base.TurnipSeeds"), TEXT("Base.PotatoSeeds"), TEXT("Base.CabbageSeeds")})
			{
				const FPrimaryAssetId SeedId(UVestigeItemData::AssetType, Name);
				const FVestigeShopOffer* Offer = Shop->FindOffer(SeedId);
				ASSERT_THAT(IsNotNull(Offer, Name));
				const UVestigeItemData* SeedItem = LoadContent<UVestigeItemData>(SeedId);
				ASSERT_THAT(IsNotNull(SeedItem, Name));
				const UFarmSeedFragment* Seed = SeedItem->FindFragment<UFarmSeedFragment>();
				ASSERT_THAT(IsNotNull(Seed, Name));
				const UFarmCropData* Crop = LoadContent<UFarmCropData>(Seed->GetCropId());
				ASSERT_THAT(IsNotNull(Crop, Name));
				const UVestigeItemData* Harvest = LoadContent<UVestigeItemData>(Crop->GetHarvestItemId());
				ASSERT_THAT(IsNotNull(Harvest, Name));
				const int64 Revenue = static_cast<int64>(Crop->GetYield()) * Harvest->GetSellPrice();
				ASSERT_THAT(IsTrue(Revenue >= 2LL * Offer->Price, Name));
			}
		}

		TEST_METHOD(ThePotatoAndCabbageSeedsPlantTheirCrops)
		{
			const TPair<const TCHAR*, const TCHAR*> Seeds[] = {
				{TEXT("Base.PotatoSeeds"), TEXT("Base.Potato")}, {TEXT("Base.CabbageSeeds"), TEXT("Base.Cabbage")}};
			for (const TPair<const TCHAR*, const TCHAR*>& Seed : Seeds)
			{
				const UVestigeItemData* Item = LoadContent<UVestigeItemData>(FPrimaryAssetId(UVestigeItemData::AssetType, Seed.Key));
				ASSERT_THAT(IsNotNull(Item, Seed.Key));
				const UFarmSeedFragment* SeedFragment = Item->FindFragment<UFarmSeedFragment>();
				ASSERT_THAT(IsNotNull(SeedFragment, Seed.Key));
				ASSERT_THAT(IsTrue(SeedFragment->GetCropId() == FPrimaryAssetId(UFarmCropData::AssetType, Seed.Value), Seed.Key));
				const UVestigeToolFragment* ToolFragment = Item->FindFragment<UVestigeToolFragment>();
				ASSERT_THAT(IsNotNull(ToolFragment, Seed.Key));
				ASSERT_THAT(
					IsTrue(ToolFragment->GetToolId() == FPrimaryAssetId(UVestigeToolData::AssetType, TEXT("Base.Seeds")), Seed.Key));
			}
		}

#if WITH_EDITOR
		bool PassesValidation(const UObject& Object)
		{
			FDataValidationContext Context;
			const EDataValidationResult Result = Object.IsDataValid(Context);
			return Result != EDataValidationResult::Invalid && Context.GetNumErrors() == 0;
		}

		/** One asset for the validation tables: its name is the assert message, Make builds a fresh object each time. */
		struct FValidationRow
		{
			const TCHAR* Name;
			TFunction<const UObject&()> Make;
		};

		UVestigeItemData& MakeItemWithTool(const FPrimaryAssetId& ToolId)
		{
			UVestigeItemData& Item = MakeItem();
			UVestigeToolFragment& Tool = Spawner.SpawnObject<UVestigeToolFragment>();
			Tool.SetToolIdForTests(ToolId);
			Item.AddFragmentForTests(&Tool);
			return Item;
		}

		/** A water container with the stack size and capacity given. */
		UFarmWaterContainerFragment& MakeWaterContainer(int32 StackSize, int32 Capacity)
		{
			UVestigeItemData& Item = MakeItem();
			Item.SetMaxStackSizeForTests(StackSize);
			UFarmWaterContainerFragment* Container = NewObject<UFarmWaterContainerFragment>(&Item);
			Item.AddFragmentForTests(Container);
			Container->SetCapacityForTests(Capacity);
			return *Container;
		}

		TEST_METHOD(AnItemOrFragmentWithABrokenFieldIsInvalid)
		{
			UVestigeItemData& Baseline = MakeItem();
			AddSeedFragment(Baseline, TurnipCropId);
			ASSERT_THAT(IsTrue(PassesValidation(Baseline), TEXT("the baseline item is valid")));
			ASSERT_THAT(IsTrue(PassesValidation(MakeWaterContainer(1, 8)), TEXT("the baseline water container is valid")));

			const TArray<FValidationRow> Rows = {
				{TEXT("a stack size below one"),
					[this]() -> const UObject&
					{
						UVestigeItemData& Item = MakeItem();
						Item.SetMaxStackSizeForTests(0);
						return Item;
					}},
				{TEXT("an empty fragment entry"),
					[this]() -> const UObject&
					{
						UVestigeItemData& Item = MakeItem();
						Item.AddFragmentForTests(nullptr);
						return Item;
					}},
				{TEXT("two fragments of the same class"),
					[this]() -> const UObject&
					{
						UVestigeItemData& Item = MakeItem();
						AddSeedFragment(Item, TurnipCropId);
						AddSeedFragment(Item, TurnipCropId);
						return Item;
					}},
				{TEXT("a water container that stacks"),
					[this]() -> const UObject&
					{
						return MakeWaterContainer(5, 8);
					}},
				{TEXT("a water container that holds none"),
					[this]() -> const UObject&
					{
						return MakeWaterContainer(1, 0);
					}},
				{TEXT("a seed without a crop"),
					[this]() -> const UObject&
					{
						UVestigeItemData& Item = MakeItem();
						AddSeedFragment(Item, FPrimaryAssetId());
						return Item;
					}},
				{TEXT("a seed naming another content type"),
					[this]() -> const UObject&
					{
						UVestigeItemData& Item = MakeItem();
						AddSeedFragment(Item, FPrimaryAssetId(UVestigeToolData::AssetType, TEXT("Base.Hoe")));
						return Item;
					}},
				{TEXT("a seed naming an unknown crop"),
					[this]() -> const UObject&
					{
						UVestigeItemData& Item = MakeItem();
						AddSeedFragment(Item, FPrimaryAssetId(UFarmCropData::AssetType, TEXT("Test.NoSuchCrop")));
						return Item;
					}},
				{TEXT("a tool fragment without a tool"),
					[this]() -> const UObject&
					{
						return MakeItemWithTool(FPrimaryAssetId());
					}},
				{TEXT("a tool fragment naming another content type"),
					[this]() -> const UObject&
					{
						return MakeItemWithTool(FPrimaryAssetId(UFarmCropData::AssetType, TEXT("Base.Turnip")));
					}},
				{TEXT("a tool fragment naming an unknown tool"),
					[this]() -> const UObject&
					{
						return MakeItemWithTool(FPrimaryAssetId(UVestigeToolData::AssetType, TEXT("Test.NoSuchTool")));
					}},
			};

			for (const FValidationRow& Row : Rows)
			{
				static_cast<void>(Assert.IsFalse(PassesValidation(Row.Make()), Row.Name));
			}
		}

		TEST_METHOD(AnItemOrFragmentWithValidFieldsIsValid)
		{
			const TArray<FValidationRow> Rows = {
				{TEXT("a seed with a known crop"),
					[this]() -> const UObject&
					{
						UVestigeItemData& Item = MakeItem();
						AddSeedFragment(Item, TurnipCropId);
						return Item;
					}},
				{TEXT("a water container that doesn't stack"),
					[this]() -> const UObject&
					{
						return MakeWaterContainer(1, 8);
					}},
				{TEXT("a tool fragment with a known tool"),
					[this]() -> const UObject&
					{
						return MakeItemWithTool(FPrimaryAssetId(UVestigeToolData::AssetType, TEXT("Base.Hoe")));
					}},
			};

			for (const FValidationRow& Row : Rows)
			{
				static_cast<void>(Assert.IsTrue(PassesValidation(Row.Make()), Row.Name));
			}
		}
#endif

		TEST_METHOD(TheIconIsInTheIconsBundle)
		{
			const UVestigeItemData* Turnip = LoadContent<UVestigeItemData>(TurnipItemId);
			ASSERT_THAT(IsNotNull(Turnip));
			ASSERT_THAT(IsFalse(Turnip->GetIcon().IsNull()));

			// The bundle is what lets a widget load the icon by the item's ID without the catalogue ever loading it.
			const FAssetBundleEntry Icons = UAssetManager::Get().GetAssetBundleEntry(TurnipItemId, TEXT("Icons"));
			ASSERT_THAT(IsTrue(Icons.AssetPaths.Num() == 1));
			ASSERT_THAT(IsTrue(FSoftObjectPath(Icons.AssetPaths[0]) == Turnip->GetIcon().ToSoftObjectPath()));
		}

		TEST_METHOD(EveryBaseItemHasAnIconThatLoads)
		{
			TArray<FPrimaryAssetId> Ids;
			UAssetManager::Get().GetPrimaryAssetIdList(UVestigeItemData::AssetType, Ids);
			int32 Checked = 0;
			for (const FPrimaryAssetId& Id : Ids)
			{
				if (!Id.PrimaryAssetName.ToString().StartsWith(TEXT("Base.")))
				{
					continue;
				}
				const UVestigeItemData* Item = LoadContent<UVestigeItemData>(Id);
				ASSERT_THAT(IsNotNull(Item, *Id.ToString()));
				ASSERT_THAT(IsFalse(Item->GetIcon().IsNull(), *Id.ToString()));
				ASSERT_THAT(IsNotNull(Item->GetIcon().LoadSynchronous(), *Id.ToString()));
				++Checked;
			}
			ASSERT_THAT(IsTrue(Checked >= 13));
		}

		TEST_METHOD(EveryBaseItemHasADescription)
		{
			TArray<FPrimaryAssetId> Ids;
			UAssetManager::Get().GetPrimaryAssetIdList(UVestigeItemData::AssetType, Ids);
			int32 Checked = 0;
			for (const FPrimaryAssetId& Id : Ids)
			{
				if (!Id.PrimaryAssetName.ToString().StartsWith(TEXT("Base.")))
				{
					continue;
				}
				const UVestigeItemData* Item = LoadContent<UVestigeItemData>(Id);
				ASSERT_THAT(IsNotNull(Item, *Id.ToString()));
				ASSERT_THAT(IsFalse(Item->GetDescription().IsEmptyOrWhitespace(), *Id.ToString()));
				// Localizable: gathered with a key, not a culture-invariant string set from a script.
				ASSERT_THAT(IsFalse(Item->GetDescription().IsCultureInvariant(), *Id.ToString()));
				++Checked;
			}
			ASSERT_THAT(IsTrue(Checked >= 14));
		}

#if WITH_EDITOR
		TEST_METHOD(AnItemWithoutAnIconWarnsButIsValid)
		{
			UVestigeItemData& Item = MakeItem();
			Item.SetDescriptionForTests(FText::FromString(TEXT("A description.")));
			FDataValidationContext Context;

			const EDataValidationResult Result = Item.IsDataValid(Context);

			ASSERT_THAT(IsTrue(Result != EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(Context.GetNumErrors() == 0));
			ASSERT_THAT(IsTrue(Context.GetNumWarnings() == 1));
		}

		TEST_METHOD(AnItemWithoutADescriptionWarnsButIsValid)
		{
			UVestigeItemData& Item = MakeItem();
			Item.SetIconForTests(TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/Vestige/UI/Icons/T_Icon_Turnip.T_Icon_Turnip"))));
			FDataValidationContext Context;

			const EDataValidationResult Result = Item.IsDataValid(Context);

			ASSERT_THAT(IsTrue(Result != EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(Context.GetNumErrors() == 0));
			ASSERT_THAT(IsTrue(Context.GetNumWarnings() == 1));

			Item.SetDescriptionForTests(FText::FromString(TEXT("   ")));
			FDataValidationContext Blank;
			Item.IsDataValid(Blank);
			ASSERT_THAT(IsTrue(Blank.GetNumWarnings() == 1));

			Item.SetDescriptionForTests(FText::FromString(TEXT("A description.")));
			FDataValidationContext Filled;
			Item.IsDataValid(Filled);
			ASSERT_THAT(IsTrue(Filled.GetNumWarnings() == 0));
		}

		TEST_METHOD(AnItemWithAnIconDoesNotWarn)
		{
			UVestigeItemData& Item = MakeItem();
			Item.SetIconForTests(TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/Vestige/UI/Icons/T_Icon_Turnip.T_Icon_Turnip"))));
			Item.SetDescriptionForTests(FText::FromString(TEXT("A description.")));
			FDataValidationContext Context;

			Item.IsDataValid(Context);

			ASSERT_THAT(IsTrue(Context.GetNumWarnings() == 0));
		}
#endif
	};
}

#endif
