// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Animation/AnimMontage.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/ActorTestSpawner.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Content/FarmCropData.h"
#include "Content/FarmSeedFragment.h"
#include "Content/VestigeAssetManager.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeDialogueData.h"
#include "Content/VestigeItemData.h"
#include "Content/VestigeShopData.h"
#include "Content/VestigeToolData.h"
#include "Content/VestigeToolFragment.h"
#include "Content/VestigeVoiceData.h"
#include "CQTest.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Farming/FarmShopDispenser.h"
#include "Farming/VestigeGameplayAbility_UseTool.h"
#include "Tests/VestigeTestInstantTools.h"
#include "Tests/VestigeTestToolAbility.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeContentTests
{
	TEST_CLASS(Content, "Vestige")
	{
		FActorTestSpawner Spawner;

		TEST_METHOD(TheProjectAssetManagerIsInUse)
		{
			// Set by AssetManagerClassName in Config/DefaultEngine.ini. Without it, duplicate content IDs go unreported.
			ASSERT_THAT(IsTrue(UAssetManager::Get().IsA<UVestigeAssetManager>()));
		}

		TEST_METHOD(TheCharacterAndDialogueTypesAreScanned)
		{
			const struct
			{
				const FPrimaryAssetType& Type;
				const TCHAR* Folder;
				int32 Count;
			} Types[] = {{UVestigeCharacterData::AssetType, TEXT("/Game/Vestige/Characters"), 1},
				{UVestigeDialogueData::AssetType, TEXT("/Game/Vestige/Dialogue"), 6}};
			for (const auto& Expected : Types)
			{
				FPrimaryAssetTypeInfo Info;
				ASSERT_THAT(IsTrue(UAssetManager::Get().GetPrimaryAssetTypeInfo(Expected.Type, Info), *Expected.Type.ToString()));
				ASSERT_THAT(IsTrue(Info.AssetScanPaths.Contains(Expected.Folder), *Expected.Type.ToString()));
				ASSERT_THAT(IsTrue(Info.Rules.CookRule == EPrimaryAssetCookRule::AlwaysCook, *Expected.Type.ToString()));

				TArray<FPrimaryAssetId> Ids;
				UAssetManager::Get().GetPrimaryAssetIdList(Expected.Type, Ids);
				ASSERT_THAT(IsTrue(Ids.Num() >= Expected.Count, *Expected.Type.ToString()));
			}
		}

		TEST_METHOD(TheVoiceTypeIsScanned)
		{
			FPrimaryAssetTypeInfo Info;
			ASSERT_THAT(IsTrue(UAssetManager::Get().GetPrimaryAssetTypeInfo(UVestigeVoiceData::AssetType, Info)));
			ASSERT_THAT(IsTrue(Info.AssetScanPaths.Contains(TEXT("/Game/Vestige/Audio/Voices"))));
			ASSERT_THAT(IsTrue(Info.Rules.CookRule == EPrimaryAssetCookRule::AlwaysCook));

			TArray<FPrimaryAssetId> Ids;
			UAssetManager::Get().GetPrimaryAssetIdList(UVestigeVoiceData::AssetType, Ids);
			ASSERT_THAT(IsTrue(Ids.Contains(FPrimaryAssetId(UVestigeVoiceData::AssetType, TEXT("Base.Hob")))));
		}

		TEST_METHOD(WellFormedContentIdsAreAccepted)
		{
			ASSERT_THAT(IsTrue(UVestigeContentData::IsWellFormedContentId(TEXT("Base.Turnip"))));
			ASSERT_THAT(IsTrue(UVestigeContentData::IsWellFormedContentId(TEXT("Base.WateringCan"))));
			ASSERT_THAT(IsTrue(UVestigeContentData::IsWellFormedContentId(TEXT("MyMod2.BlueCorn3"))));
		}

		TEST_METHOD(BadlyFormedContentIdsAreRejected)
		{
			const TCHAR* const BadIds[] = {TEXT(""), TEXT("Turnip"), TEXT("Base."), TEXT(".Turnip"), TEXT("Base.Turnip.Big"),
				TEXT("base.Turnip"), TEXT("Base.turnip"), TEXT("Base.Watering Can"), TEXT("Base.Watering_Can"), TEXT("Base.1Turnip")};
			for (const TCHAR* BadId : BadIds)
			{
				ASSERT_THAT(IsFalse(UVestigeContentData::IsWellFormedContentId(BadId)));
			}
		}

		TEST_METHOD(PrimaryAssetIdIsBuiltFromTheTypeAndContentId)
		{
			UFarmCropData& Crop = Spawner.SpawnObject<UFarmCropData>();
			ASSERT_THAT(IsFalse(Crop.GetPrimaryAssetId().IsValid()));

			Crop.SetContentIdForTests(TEXT("Base.Turnip"));

			ASSERT_THAT(IsTrue(Crop.GetPrimaryAssetId() == FPrimaryAssetId(UFarmCropData::AssetType, TEXT("Base.Turnip"))));
		}

		TEST_METHOD(DuplicateContentIdsAreFoundWithEveryPackage)
		{
			const FPrimaryAssetId Turnip(UFarmCropData::AssetType, TEXT("Base.Turnip"));
			const FPrimaryAssetId Hoe(UVestigeToolData::AssetType, TEXT("Base.Hoe"));
			const TPair<FPrimaryAssetId, FName> Assets[] = {{Turnip, TEXT("/Game/Vestige/Crops/DA_Crop_Turnip")},
				{Hoe, TEXT("/Game/Vestige/Tools/DA_Tool_Hoe")}, {Turnip, TEXT("/Game/Vestige/Crops/DA_Crop_TurnipCopy")}};

			const TArray<FVestigeDuplicateContentId> Duplicates = UVestigeAssetManager::FindDuplicateContentIds(Assets);

			ASSERT_THAT(IsTrue(Duplicates.Num() == 1));
			ASSERT_THAT(IsTrue(Duplicates[0].Id == Turnip));
			ASSERT_THAT(IsTrue(Duplicates[0].Packages.Num() == 2));
		}

		TEST_METHOD(TheSameNameInTwoContentTypesIsNotADuplicate)
		{
			const TPair<FPrimaryAssetId, FName> Assets[] = {
				{FPrimaryAssetId(UFarmCropData::AssetType, TEXT("Base.Seeds")), TEXT("/Game/A")},
				{FPrimaryAssetId(UVestigeToolData::AssetType, TEXT("Base.Seeds")), TEXT("/Game/B")}};

			ASSERT_THAT(IsTrue(UVestigeAssetManager::FindDuplicateContentIds(Assets).IsEmpty()));
		}

		TEST_METHOD(EveryToolNamesAToolAbility)
		{
			Spawner.InitializeGameSubsystems();
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			TArray<FPrimaryAssetId> ToolIds;
			UAssetManager::Get().GetPrimaryAssetIdList(UVestigeToolData::AssetType, ToolIds);
			ASSERT_THAT(IsFalse(ToolIds.IsEmpty()));

			for (const FPrimaryAssetId& ToolId : ToolIds)
			{
				const UVestigeToolData* Tool = Catalog->Find<UVestigeToolData>(ToolId);
				ASSERT_THAT(IsNotNull(Tool, *ToolId.ToString()));
				const UClass* Ability = Tool->GetAbility();
				ASSERT_THAT(IsNotNull(Ability, *ToolId.ToString()));
				ASSERT_THAT(IsTrue(Ability->IsChildOf<UVestigeGameplayAbility_UseTool>(), *ToolId.ToString()));
				ASSERT_THAT(IsFalse(Ability->HasAnyClassFlags(CLASS_Abstract), *ToolId.ToString()));
			}
		}

		/** A seed without a tool fragment would harvest instead of plant when held. */
		TEST_METHOD(EverySeedItemNamesATool)
		{
			TArray<FPrimaryAssetId> ItemIds;
			UAssetManager::Get().GetPrimaryAssetIdList(UVestigeItemData::AssetType, ItemIds);
			ASSERT_THAT(IsFalse(ItemIds.IsEmpty()));

			for (const FPrimaryAssetId& ItemId : ItemIds)
			{
				const UVestigeItemData* Item = Cast<UVestigeItemData>(UAssetManager::Get().GetPrimaryAssetPath(ItemId).TryLoad());
				ASSERT_THAT(IsNotNull(Item, *ItemId.ToString()));
				if (Item->FindFragment<UFarmSeedFragment>())
				{
					ASSERT_THAT(IsNotNull(Item->FindFragment<UVestigeToolFragment>(), *ItemId.ToString()));
				}
			}
		}

		/**
		 * Every crop can be planted: some seed item names it. A crop without one is unreachable. A later roadmap item (mutated
		 * crops, found rather than bought) may add a named exception here.
		 */
		TEST_METHOD(EveryCropHasASeedItem)
		{
			TArray<FPrimaryAssetId> CropIds;
			UAssetManager::Get().GetPrimaryAssetIdList(UFarmCropData::AssetType, CropIds);
			ASSERT_THAT(IsFalse(CropIds.IsEmpty()));
			TArray<FPrimaryAssetId> ItemIds;
			UAssetManager::Get().GetPrimaryAssetIdList(UVestigeItemData::AssetType, ItemIds);

			TSet<FPrimaryAssetId> PlantedCrops;
			for (const FPrimaryAssetId& ItemId : ItemIds)
			{
				const UVestigeItemData* Item = Cast<UVestigeItemData>(UAssetManager::Get().GetPrimaryAssetPath(ItemId).TryLoad());
				ASSERT_THAT(IsNotNull(Item, *ItemId.ToString()));
				if (const UFarmSeedFragment* Seed = Item->FindFragment<UFarmSeedFragment>())
				{
					PlantedCrops.Add(Seed->GetCropId());
				}
			}

			for (const FPrimaryAssetId& CropId : CropIds)
			{
				ASSERT_THAT(IsTrue(PlantedCrops.Contains(CropId), *CropId.ToString()));
			}
		}

		/** A shop offers exactly these items, in this order, each at a positive price and found by its item. */
		void CheckShopStock(const TCHAR* ShopName, const TArray<const TCHAR*>& ExpectedItems)
		{
			Spawner.InitializeGameSubsystems();
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			const UVestigeShopData* Shop = Catalog->Find<UVestigeShopData>(FPrimaryAssetId(UVestigeShopData::AssetType, ShopName));
			ASSERT_THAT(IsNotNull(Shop, ShopName));

			const TArray<FVestigeShopOffer>& Offers = Shop->GetOffers();
			ASSERT_THAT(AreEqual(Offers.Num(), ExpectedItems.Num()));
			for (int32 Index = 0; Index < ExpectedItems.Num(); ++Index)
			{
				const TCHAR* Name = ExpectedItems[Index];
				const FPrimaryAssetId ItemId(UVestigeItemData::AssetType, Name);
				ASSERT_THAT(IsTrue(Offers[Index].ItemId == ItemId, Name));
				ASSERT_THAT(IsTrue(Offers[Index].Price > 0, Name));
				ASSERT_THAT(IsNotNull(Catalog->Find<UVestigeItemData>(ItemId), Name));
				ASSERT_THAT(IsTrue(Shop->FindOffer(ItemId) == &Offers[Index], Name));
			}
			// An item the shop doesn't sell has no offer, never a free one.
			ASSERT_THAT(IsNull(Shop->FindOffer(FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Base.Turnip")))));
		}

		/** The turnip is first: the seed dispenser starts on it. */
		TEST_METHOD(TheFarmShopStocksTheFourSeeds)
		{
			CheckShopStock(TEXT("Base.FarmShop"),
				{TEXT("Base.TurnipSeeds"), TEXT("Base.PotatoSeeds"), TEXT("Base.CabbageSeeds"), TEXT("Base.CleanupCropSeeds")});
		}

		TEST_METHOD(TheFarmMachineShopStocksTheSprinkler) { CheckShopStock(TEXT("Base.FarmMachineShop"), {TEXT("Base.Sprinkler")}); }

		static constexpr const TCHAR* SeedDispenserPath = TEXT("/Game/Vestige/Blueprints/BP_ShopDispenser_Seeds.BP_ShopDispenser_Seeds_C");
		static constexpr const TCHAR* MachineDispenserPath =
			TEXT("/Game/Vestige/Blueprints/BP_ShopDispenser_Machines.BP_ShopDispenser_Machines_C");

		/** Each of the two dispenser Blueprints names its shop and wears its brand's cabinet. */
		TEST_METHOD(TheDispenserBlueprintsNameTheirShopAndCabinet)
		{
			const struct
			{
				const TCHAR* Path;
				const TCHAR* Shop;
				const TCHAR* Cabinet;
			} Expected[] = {{SeedDispenserPath, TEXT("Base.FarmShop"), TEXT("SM_ShopDispenser_SureSprout")},
				{MachineDispenserPath, TEXT("Base.FarmMachineShop"), TEXT("SM_ShopDispenser_Hearthwell")}};
			for (const auto& Entry : Expected)
			{
				UClass* DispenserClass = LoadClass<AFarmShopDispenser>(nullptr, Entry.Path);
				ASSERT_THAT(IsNotNull(DispenserClass, Entry.Path));
				AFarmShopDispenser* Dispenser = GetMutableDefault<AFarmShopDispenser>(DispenserClass);

				ASSERT_THAT(IsTrue(Dispenser->GetShopId() == FPrimaryAssetId(UVestigeShopData::AssetType, Entry.Shop), Entry.Path));
				// The actor has two mesh components; the cabinet is found by its name.
				const UStaticMeshComponent* Cabinet =
					Cast<UStaticMeshComponent>(Dispenser->GetDefaultSubobjectByName(TEXT("DispenserMesh")));
				ASSERT_THAT(IsNotNull(Cabinet, Entry.Path));
				ASSERT_THAT(IsNotNull(Cabinet->GetStaticMesh().Get(), Entry.Path));
				ASSERT_THAT(AreEqual(Cabinet->GetStaticMesh()->GetName(), FString(Entry.Cabinet)));
			}
		}

		AFarmShopDispenser& SpawnDispenser(const TCHAR* Path)
		{
			UClass* DispenserClass = LoadClass<AFarmShopDispenser>(nullptr, Path);
			check(DispenserClass);
			AFarmShopDispenser& Dispenser = Spawner.SpawnActor<AFarmShopDispenser>(FActorSpawnParameters(), DispenserClass);
			Dispenser.DispatchBeginPlay();
			return Dispenser;
		}

		/** Everything the farm's shops sell stands in its cabinet's window, inside it: 44 deep, 58 wide, 29 high. */
		TEST_METHOD(EveryOfferOfTheFarmsShopsShowsInTheWindow)
		{
			Spawner.InitializeGameSubsystems();
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			for (const TCHAR* Path : {SeedDispenserPath, MachineDispenserPath})
			{
				AFarmShopDispenser& Dispenser = SpawnDispenser(Path);
				const UVestigeShopData* Shop = Catalog->Find<UVestigeShopData>(Dispenser.GetShopId());
				ASSERT_THAT(IsNotNull(Shop, Path));
				const UStaticMeshComponent* Window = nullptr;
				TInlineComponentArray<UStaticMeshComponent*> Meshes(&Dispenser);
				for (const UStaticMeshComponent* Mesh : Meshes)
				{
					Window = Mesh->GetFName() == TEXT("DisplayItem") ? Mesh : Window;
				}
				ASSERT_THAT(IsNotNull(Window, Path));

				for (int32 Index = 0; Index < Shop->GetOffers().Num(); ++Index)
				{
					const FString Offer = Dispenser.GetItemId().ToString();
					ASSERT_THAT(IsNotNull(Window->GetStaticMesh().Get(), *Offer));
					const FBox Bounds = Window->GetStaticMesh()->GetBoundingBox();
					const double Scale = Window->GetRelativeScale3D().X;
					ASSERT_THAT(IsTrue(2.0 * Scale * FMath::Max(-Bounds.Min.X, Bounds.Max.X) <= 44.01, *Offer));
					ASSERT_THAT(IsTrue(2.0 * Scale * FMath::Max(-Bounds.Min.Y, Bounds.Max.Y) <= 58.01, *Offer));
					ASSERT_THAT(IsTrue(Scale * Bounds.Max.Z <= 29.01, *Offer));
					IVestigeInteractable::Execute_Step(&Dispenser, nullptr, 1);
				}
			}
		}

		/** The window's light has no shadows to stop it, so its reach must: not to the ground, out of the back, or to a neighbour. */
		TEST_METHOD(TheDispensersWindowLightStaysOffTheGroundAndTheNeighbour)
		{
			constexpr double Pitch = 100.0;
			Spawner.InitializeGameSubsystems();
			for (const TCHAR* Path : {SeedDispenserPath, MachineDispenserPath})
			{
				const AFarmShopDispenser& Dispenser = SpawnDispenser(Path);
				const USpotLightComponent* Light = Dispenser.FindComponentByClass<USpotLightComponent>();
				ASSERT_THAT(IsNotNull(Light, Path));
				ASSERT_THAT(IsFalse(Light->CastShadows, Path));

				const UStaticMeshComponent* Cabinet = Cast<UStaticMeshComponent>(Light->GetAttachParent());
				ASSERT_THAT(IsTrue(Cabinet && Cabinet->GetStaticMesh(), Path));
				const FBox Bounds = Cabinet->GetStaticMesh()->GetBoundingBox();
				const FVector Lamp = Light->GetRelativeLocation();
				const double Radius = Light->AttenuationRadius;
				ASSERT_THAT(IsTrue(Lamp.Z - Radius > Bounds.Min.Z, Path));
				ASSERT_THAT(IsTrue(Lamp.X - Radius > Bounds.Min.X, Path));

				// The sphere is wider than the gap to the neighbour; the cone isn't. Its furthest point sideways is on its edge.
				const double AxisToSide = FMath::Acos(FMath::Abs(Light->GetRelativeRotation().Vector().Y));
				const double SideReach = Radius * FMath::Cos(FMath::Max(0.0, AxisToSide - Light->GetHalfConeAngle()));
				ASSERT_THAT(IsTrue(FMath::Abs(Lamp.Y) + SideReach < Pitch - Bounds.Max.Y, Path));
			}
		}

		/** The sprinkler's cabinet is not called what the seed cabinet is called: each card is titled with what is on offer. */
		TEST_METHOD(TheTwoCabinetsCardsHaveDifferentTitles)
		{
			Spawner.InitializeGameSubsystems();
			TArray<FString> Titles;
			for (const TCHAR* Path : {SeedDispenserPath, MachineDispenserPath})
			{
				FText Name;
				FText Details;
				IVestigeInteractable::Execute_GetTargetCardInfo(&SpawnDispenser(Path), nullptr, FVestigeInteractionOption(), Name, Details);
				Titles.Add(Name.ToString());
			}
			ASSERT_THAT(AreEqual(Titles[0], FString(TEXT("Turnip Seeds"))));
			ASSERT_THAT(AreEqual(Titles[1], FString(TEXT("Sprinkler"))));
		}

		/** The tool meets the soil after the use starts and before it ends, so there is a wind-up and a follow-through. */
		TEST_METHOD(TheBaseToolsImpactIsInsideTheirUse)
		{
			Spawner.InitializeGameSubsystems();
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			for (const FName ToolName : FVestigeTestInstantTools::BaseToolIds)
			{
				const UVestigeToolData* Tool = Catalog->Find<UVestigeToolData>(FPrimaryAssetId(UVestigeToolData::AssetType, ToolName));
				ASSERT_THAT(IsNotNull(Tool, *ToolName.ToString()));
				ASSERT_THAT(IsTrue(Tool->GetImpactSeconds() > 0.f, *ToolName.ToString()));
				ASSERT_THAT(IsTrue(Tool->GetImpactSeconds() < Tool->GetUseSeconds(), *ToolName.ToString()));
			}
		}

		/** The use montage plays over the walking legs: its own slot, with blends that don't eat the 0.5 s use. */
		TEST_METHOD(TheBaseToolsMontagesUseTheUpperBodySlot)
		{
			constexpr float MaxBlendSeconds = 0.05f;
			Spawner.InitializeGameSubsystems();
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			for (const FName ToolName : FVestigeTestInstantTools::BaseToolIds)
			{
				const FPrimaryAssetId ToolId(UVestigeToolData::AssetType, ToolName);
				const UVestigeToolData* Tool = Catalog->Find<UVestigeToolData>(ToolId);
				ASSERT_THAT(IsNotNull(Tool, *ToolName.ToString()));

				// Every base tool has one, and it is loaded with the content: the getter is null otherwise.
				const UAnimMontage* Montage = Tool->GetUseMontage();
				ASSERT_THAT(IsNotNull(Montage, *ToolName.ToString()));
				ASSERT_THAT(IsTrue(Montage->SlotAnimTracks.Num() == 1, *ToolName.ToString()));
				ASSERT_THAT(IsTrue(Montage->SlotAnimTracks[0].SlotName == TEXT("UpperBody"), *ToolName.ToString()));
				ASSERT_THAT(IsTrue(Montage->BlendIn.GetBlendTime() <= MaxBlendSeconds, *ToolName.ToString()));
				ASSERT_THAT(IsTrue(Montage->BlendOut.GetBlendTime() <= MaxBlendSeconds, *ToolName.ToString()));

				// Preloaded with the content, never loaded during play.
				const FAssetBundleEntry Visuals = UAssetManager::Get().GetAssetBundleEntry(ToolId, UVestigeContentData::VisualsBundle);
				ASSERT_THAT(IsTrue(Visuals.AssetPaths.Contains(FSoftObjectPath(Montage).GetAssetPath()), *ToolName.ToString()));
			}
		}

		/** The animation and the use run as long as each other, or the swing would be cut short or hang before the next use. */
		TEST_METHOD(TheBaseToolsMontagesLastAsLongAsTheirUse)
		{
			constexpr float ToleranceSeconds = 0.01f;
			Spawner.InitializeGameSubsystems();
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			for (const FName ToolName : FVestigeTestInstantTools::BaseToolIds)
			{
				const UVestigeToolData* Tool = Catalog->Find<UVestigeToolData>(FPrimaryAssetId(UVestigeToolData::AssetType, ToolName));
				ASSERT_THAT(IsNotNull(Tool, *ToolName.ToString()));
				const UAnimMontage* Montage = Tool->GetUseMontage();
				ASSERT_THAT(IsNotNull(Montage, *ToolName.ToString()));
				ASSERT_THAT(IsTrue(FMath::Abs(Montage->GetPlayLength() - Tool->GetUseSeconds()) <= ToleranceSeconds, *ToolName.ToString()));
			}
		}

#if WITH_EDITOR
		/** A tool whose impact comes after its use ended would never change the farm. */
		TEST_METHOD(ImpactSecondsCantExceedUseSeconds)
		{
			UVestigeToolData& Tool = MakeValidTool();
			const float UseSeconds = Tool.GetUseSeconds();
			ASSERT_THAT(IsTrue(IsToolValid(Tool)));

			Tool.SetImpactSecondsForTests(UseSeconds);
			ASSERT_THAT(IsTrue(IsToolValid(Tool)));

			Tool.SetImpactSecondsForTests(UseSeconds + 0.1f);
			ASSERT_THAT(IsFalse(IsToolValid(Tool)));
		}

		/** The engine's parent fallback only holds if an override is a child of its action's cue. */
		TEST_METHOD(ACueOverrideMustBeAChildOfItsAction)
		{
			UVestigeToolData& Tool = MakeValidTool();

			Tool.SetCueOverridesForTests({{VestigeGameplayTags::GameplayCue_Farm_Till, VestigeGameplayTags::GameplayCue_Farm_Till}});
			ASSERT_THAT(IsTrue(IsToolValid(Tool)));

			Tool.SetCueOverridesForTests({{VestigeGameplayTags::GameplayCue_Farm_Till, VestigeGameplayTags::GameplayCue_Farm_Plant}});
			ASSERT_THAT(IsFalse(IsToolValid(Tool)));

			Tool.SetCueOverridesForTests({{FGameplayTag(), VestigeGameplayTags::GameplayCue_Farm_Plant}});
			ASSERT_THAT(IsFalse(IsToolValid(Tool)));
		}

		/** A tool that would pass validation but for what the test changes. */
		UVestigeToolData& MakeValidTool()
		{
			UVestigeToolData& Tool = Spawner.SpawnObject<UVestigeToolData>();
			Tool.SetContentIdForTests(TEXT("Test.Tool"));
			Tool.SetAbilityForTests(UVestigeTestToolAbility::StaticClass());
			return Tool;
		}

		static bool IsToolValid(const UVestigeToolData& Tool)
		{
			FDataValidationContext Context;
			return Tool.IsDataValid(Context) != EDataValidationResult::Invalid && Context.GetNumErrors() == 0;
		}

		/** Only the first offer of an item is ever found, so a second one's price would silently do nothing. */
		TEST_METHOD(AShopOfferingAnItemTwiceIsInvalid)
		{
			FVestigeShopOffer Offer;
			Offer.ItemId = FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Base.TurnipSeeds"));
			Offer.Price = 10;
			UVestigeShopData& Shop = Spawner.SpawnObject<UVestigeShopData>();
			Shop.SetContentIdForTests(TEXT("Test.Shop"));
			Shop.AddOfferForTests(Offer);
			FDataValidationContext Once;
			ASSERT_THAT(IsTrue(Shop.IsDataValid(Once) != EDataValidationResult::Invalid));
			ASSERT_THAT(AreEqual(Once.GetNumErrors(), 0));

			Offer.Price = 12;
			Shop.AddOfferForTests(Offer);
			FDataValidationContext Twice;

			ASSERT_THAT(IsTrue(Shop.IsDataValid(Twice) == EDataValidationResult::Invalid));
			ASSERT_THAT(AreEqual(Twice.GetNumErrors(), 1));
		}

		TEST_METHOD(AShopOfferWithoutAKnownItemOrAPriceIsInvalid)
		{
			const FPrimaryAssetId Bad[] = {FPrimaryAssetId(), FPrimaryAssetId(UFarmCropData::AssetType, TEXT("Base.Turnip")),
				FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Gone.Seeds"))};
			for (const FPrimaryAssetId& ItemId : Bad)
			{
				UVestigeShopData& Shop = Spawner.SpawnObject<UVestigeShopData>();
				Shop.SetContentIdForTests(TEXT("Test.Shop"));
				FVestigeShopOffer Offer;
				Offer.ItemId = ItemId;
				Offer.Price = 10;
				Shop.AddOfferForTests(Offer);
				FDataValidationContext Context;
				ASSERT_THAT(IsTrue(Shop.IsDataValid(Context) == EDataValidationResult::Invalid, ItemId.ToString()));
			}

			UVestigeShopData& Free = Spawner.SpawnObject<UVestigeShopData>();
			Free.SetContentIdForTests(TEXT("Test.Shop"));
			FVestigeShopOffer FreeOffer;
			FreeOffer.ItemId = FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Base.TurnipSeeds"));
			FreeOffer.Price = 0;
			Free.AddOfferForTests(FreeOffer);
			FDataValidationContext Context;
			ASSERT_THAT(IsTrue(Free.IsDataValid(Context) == EDataValidationResult::Invalid));
		}

		/**
		 * /Game/MetaHumans is Epic's content on one PC and isn't in the repository, so whatever needs it, directly or through
		 * another of our packages, would be broken in a clone. Hard and soft references both count.
		 */
		TEST_METHOD(NothingNeedsTheMetaHumanFolder)
		{
			IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
			Registry.WaitForCompletion();
			TArray<FAssetData> Assets;
			Registry.GetAssetsByPath(TEXT("/Game/Vestige"), Assets, true);
			Registry.GetAssetsByPath(TEXT("/Game/Maps"), Assets, true);
			ASSERT_THAT(IsFalse(Assets.IsEmpty()));

			TArray<FName> ToCheck;
			TSet<FName> Seen;
			for (const FAssetData& Asset : Assets)
			{
				bool bAlreadySeen = false;
				Seen.Add(Asset.PackageName, &bAlreadySeen);
				if (!bAlreadySeen)
				{
					ToCheck.Add(Asset.PackageName);
				}
			}

			// The list grows while it is walked: every /Game package our own lead to is followed once.
			for (int32 Index = 0; Index < ToCheck.Num(); ++Index)
			{
				const FName Package = ToCheck[Index];
				TArray<FName> Dependencies;
				Registry.GetDependencies(Package, Dependencies, UE::AssetRegistry::EDependencyCategory::Package);
				for (const FName Dependency : Dependencies)
				{
					const FString Path = Dependency.ToString();
					if (Path.StartsWith(TEXT("/Game/MetaHumans/")))
					{
						AddError(FString::Printf(TEXT("%s depends on %s."), *Package.ToString(), *Path));
						continue;
					}
					bool bAlreadySeen = false;
					Seen.Add(Dependency, &bAlreadySeen);
					if (!bAlreadySeen && Path.StartsWith(TEXT("/Game/")))
					{
						ToCheck.Add(Dependency);
					}
				}
			}
		}

		TEST_METHOD(EveryBaseCharacterHasADescription)
		{
			TArray<FPrimaryAssetId> Ids;
			UAssetManager::Get().GetPrimaryAssetIdList(UVestigeCharacterData::AssetType, Ids);
			int32 Checked = 0;
			for (const FPrimaryAssetId& Id : Ids)
			{
				if (!Id.PrimaryAssetName.ToString().StartsWith(TEXT("Base.")))
				{
					continue;
				}
				const UVestigeCharacterData* Character =
					Cast<UVestigeCharacterData>(UAssetManager::Get().GetPrimaryAssetPath(Id).TryLoad());
				ASSERT_THAT(IsNotNull(Character, *Id.ToString()));
				ASSERT_THAT(IsFalse(Character->GetDescription().IsEmptyOrWhitespace(), *Id.ToString()));
				ASSERT_THAT(IsFalse(Character->GetDescription().IsCultureInvariant(), *Id.ToString()));
				++Checked;
			}
			ASSERT_THAT(IsTrue(Checked >= 1));
		}

		/** What the editor's validation reports when content is saved: no crop, item or shop may fail it. */
		TEST_METHOD(EveryCropAndItemPassesValidation)
		{
			for (const FPrimaryAssetType& Type : {UFarmCropData::AssetType, UVestigeItemData::AssetType, UVestigeShopData::AssetType})
			{
				TArray<FPrimaryAssetId> Ids;
				UAssetManager::Get().GetPrimaryAssetIdList(Type, Ids);
				ASSERT_THAT(IsFalse(Ids.IsEmpty(), *Type.ToString()));
				for (const FPrimaryAssetId& Id : Ids)
				{
					const UObject* Content = UAssetManager::Get().GetPrimaryAssetPath(Id).TryLoad();
					ASSERT_THAT(IsNotNull(Content, *Id.ToString()));
					FDataValidationContext Context;
					const EDataValidationResult Result = Content->IsDataValid(Context);
					ASSERT_THAT(IsTrue(Result != EDataValidationResult::Invalid && Context.GetNumErrors() == 0, *Id.ToString()));
				}
			}
		}
#endif
	};
}

#endif
