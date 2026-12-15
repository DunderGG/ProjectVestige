// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeZoneData.h"
#include "CQTest.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "UObject/UnrealType.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "GameMapsSettings.h"
#include "UI/VestigeHUD.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

namespace VestigeZoneTests
{
	TEST_CLASS(Zone, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeContentCatalog* Catalog = nullptr;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
		}

		TEST_METHOD(ZoneTypeIsCooked)
		{
			FPrimaryAssetTypeInfo Info;
			ASSERT_THAT(IsTrue(UAssetManager::Get().GetPrimaryAssetTypeInfo(UVestigeZoneData::AssetType, Info)));
			ASSERT_THAT(IsTrue(Info.Rules.CookRule == EPrimaryAssetCookRule::AlwaysCook));
			ASSERT_THAT(IsTrue(Info.AssetScanPaths.Contains(TEXT("/Game/Vestige/Zones"))));
		}

		TEST_METHOD(HomeFarmHasOneZoneDefinition)
		{
			TArray<const UVestigeContentData*> Definitions;
			Catalog->FindAll(UVestigeZoneData::AssetType, Definitions);
			const FSoftObjectPath HomeMap(TEXT("/Game/Maps/L_Farm.L_Farm"));
			int32 Matches = 0;
			for (const UVestigeContentData* Definition : Definitions)
			{
				const UVestigeZoneData* Zone = Cast<UVestigeZoneData>(Definition);
				ASSERT_THAT(IsNotNull(Zone));
				if (Zone->GetMap().ToSoftObjectPath() == HomeMap)
				{
					++Matches;
					ASSERT_THAT(IsTrue(Zone->GetPrimaryAssetId().IsValid()));
					ASSERT_THAT(IsFalse(Zone->GetLevelVignette().IsNull()));
					ASSERT_THAT(IsFalse(Zone->GetPanorama().IsNull()));
					ASSERT_THAT(IsFalse(Zone->GetTips().IsEmpty()));
					ASSERT_THAT(IsFalse(Zone->GetLoreNotes().IsEmpty()));
				}
			}
			ASSERT_THAT(AreEqual(Matches, 1));
		}

		TEST_METHOD(MapMatchingAcceptsPIECopiesAndRejectsOtherMaps)
		{
			TArray<const UVestigeContentData*> Definitions;
			Catalog->FindAll(UVestigeZoneData::AssetType, Definitions);
			const UVestigeZoneData* HomeZone = nullptr;
			for (const UVestigeContentData* Definition : Definitions)
			{
				const UVestigeZoneData* Zone = Cast<UVestigeZoneData>(Definition);
				if (Zone && Zone->MatchesMapPackage(TEXT("/Game/Maps/L_Farm")))
				{
					ASSERT_THAT(IsNull(HomeZone));
					HomeZone = Zone;
				}
			}
			ASSERT_THAT(IsNotNull(HomeZone));
			ASSERT_THAT(IsTrue(HomeZone->MatchesMapPackage(TEXT("/Game/Maps/UEDPIE_0_L_Farm"))));
			ASSERT_THAT(IsFalse(HomeZone->MatchesMapPackage(TEXT("/Game/Maps/L_Other"))));
			ASSERT_THAT(IsFalse(HomeZone->MatchesMapPackage(FString())));
		}
		TEST_METHOD(ZoneImagesAreInTheSeparateUIBundle)
		{
			TArray<const UVestigeContentData*> Definitions;
			Catalog->FindAll(UVestigeZoneData::AssetType, Definitions);
			ASSERT_THAT(IsFalse(Definitions.IsEmpty()));
			const TSharedPtr<FStreamableHandle> CatalogHandle = Catalog->GetLoadHandleForTests();
			ASSERT_THAT(IsTrue(CatalogHandle.IsValid()));
			TArray<FSoftObjectPath> CatalogPaths;
			CatalogHandle->GetRequestedAssets(CatalogPaths);
			for (const UVestigeContentData* Definition : Definitions)
			{
				const UVestigeZoneData* Zone = Cast<UVestigeZoneData>(Definition);
				ASSERT_THAT(IsNotNull(Zone));
				const FAssetBundleEntry Bundle =
					UAssetManager::Get().GetAssetBundleEntry(Zone->GetPrimaryAssetId(), UVestigeZoneData::UIBundle);
				TArray<FSoftObjectPath> Images = {Zone->GetLevelVignette().ToSoftObjectPath(), Zone->GetPanorama().ToSoftObjectPath()};
				for (const FVestigeZoneDestination& Destination : Zone->GetDestinations())
				{
					Images.Add(Destination.Icon.ToSoftObjectPath());
				}
				for (const FSoftObjectPath& Image : Images)
				{
					ASSERT_THAT(IsTrue(Image.IsValid()));
					ASSERT_THAT(IsTrue(Bundle.AssetPaths.Contains(Image.GetAssetPath()), *Image.ToString()));
					ASSERT_THAT(IsFalse(CatalogPaths.Contains(Image), *Image.ToString()));
				}
				// Request the UI assets independently, as the HUD does.
				TSharedPtr<FStreamableHandle> ImagesHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Images);
				ASSERT_THAT(IsTrue(ImagesHandle.IsValid()));
				ImagesHandle->WaitUntilComplete();
				for (const FSoftObjectPath& Image : Images)
				{
					ASSERT_THAT(IsNotNull(Image.ResolveObject(), *Image.ToString()));
				}
				ImagesHandle->ReleaseHandle();
			}
		}

#if WITH_EDITOR
		TEST_METHOD(TheFarmGameModeHudSelectsItsZone)
		{
			UWorld* Map = LoadObject<UWorld>(nullptr, TEXT("/Game/Maps/L_Farm.L_Farm"));
			ASSERT_THAT(IsTrue(Map && Map->PersistentLevel));
			const AWorldSettings* Settings = Map->GetWorldSettings();
			ASSERT_THAT(IsNotNull(Settings));

			// A map's World Settings override takes precedence over the project default.
			const UClass* GameModeClass = Settings->DefaultGameMode.Get();
			if (!GameModeClass)
			{
				GameModeClass = LoadClass<AGameModeBase>(nullptr, *UGameMapsSettings::GetGlobalDefaultGameMode());
			}
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass.Get();
			ASSERT_THAT(IsTrue(HudClass && HudClass->IsChildOf<AVestigeHUD>()));
			const AVestigeHUD* HudDefaults = HudClass->GetDefaultObject<AVestigeHUD>();
			const FStructProperty* ZoneProperty = FindFProperty<FStructProperty>(AVestigeHUD::StaticClass(), TEXT("ZoneId"));
			ASSERT_THAT(IsNotNull(ZoneProperty));
			const FPrimaryAssetId& ZoneId = *ZoneProperty->ContainerPtrToValuePtr<FPrimaryAssetId>(HudDefaults);
			const UVestigeZoneData* Zone = Catalog->Find<UVestigeZoneData>(ZoneId);
			ASSERT_THAT(IsNotNull(Zone));
			ASSERT_THAT(IsTrue(Zone->MatchesMapPackage(Map->GetOutermost()->GetName())));
		}
		TEST_METHOD(StaleAndWrongClassImagesFailValidation)
		{
			TArray<const UVestigeContentData*> Definitions;
			Catalog->FindAll(UVestigeZoneData::AssetType, Definitions);
			ASSERT_THAT(IsFalse(Definitions.IsEmpty()));
			const UVestigeZoneData* Original = Cast<UVestigeZoneData>(Definitions[0]);
			ASSERT_THAT(IsNotNull(Original));
			UVestigeZoneData* Zone = DuplicateObject<UVestigeZoneData>(Original, GetTransientPackage());
			ASSERT_THAT(IsNotNull(Zone));
			FSoftObjectProperty* ImageProperty = FindFProperty<FSoftObjectProperty>(UVestigeZoneData::StaticClass(), TEXT("Panorama"));
			ASSERT_THAT(IsNotNull(ImageProperty));
			TSoftObjectPtr<UTexture2D>* Image = ImageProperty->ContainerPtrToValuePtr<TSoftObjectPtr<UTexture2D>>(Zone);

			*Image = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/NoSuchPackage.NoSuchPackage")));
			FDataValidationContext Missing;
			ASSERT_THAT(IsTrue(Zone->IsDataValid(Missing) == EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(Missing.GetNumErrors() > 0));

			*Image = TSoftObjectPtr<UTexture2D>(Original->GetMap().ToSoftObjectPath());
			FDataValidationContext WrongClass;
			ASSERT_THAT(IsTrue(Zone->IsDataValid(WrongClass) == EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(WrongClass.GetNumErrors() > 0));
		}
		TEST_METHOD(AnEmptyZoneFailsValidation)
		{
			UVestigeZoneData& Zone = Spawner.SpawnObject<UVestigeZoneData>();
			Zone.SetContentIdForTests(TEXT("Test.Zone"));
			FDataValidationContext Context;
			ASSERT_THAT(IsTrue(Zone.IsDataValid(Context) == EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(Context.GetNumErrors() >= 2));
		}

		TEST_METHOD(ShippedZonesPassValidation)
		{
			TArray<const UVestigeContentData*> Definitions;
			Catalog->FindAll(UVestigeZoneData::AssetType, Definitions);
			ASSERT_THAT(IsFalse(Definitions.IsEmpty()));
			for (const UVestigeContentData* Definition : Definitions)
			{
				FDataValidationContext Context;
				ASSERT_THAT(IsTrue(
					Definition->IsDataValid(Context) != EDataValidationResult::Invalid, *Definition->GetPrimaryAssetId().ToString()));
				ASSERT_THAT(AreEqual(Context.GetNumErrors(), 0));
			}
		}
#endif
	};
}

#endif
