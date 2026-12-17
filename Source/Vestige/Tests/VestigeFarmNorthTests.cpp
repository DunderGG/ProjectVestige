// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeZoneData.h"
#include "CQTest.h"
#include "UI/VestigeCompassWidget.h"

namespace VestigeFarmNorthTests
{
	TEST_CLASS(CompassNorth, "Vestige")
	{
		FActorTestSpawner Spawner;

		/** The compass bearing in degrees (0 north, 90 east) of a view yaw, for a zone's north. */
		static float BearingOf(float ViewYaw, float NorthYaw)
		{
			return FMath::Fmod(UVestigeCompassWidget::RelativeBearing(ViewYaw, NorthYaw) + 360.f, 360.f);
		}

		TEST_METHOD(FarmNorthFollowsTheLevelPlan)
		{
			// Docs/Levels/HomeFarm/README.md: east is +X (yaw 0) and north is -Y (yaw -90).
			Spawner.InitializeGameSubsystems();
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			TArray<const UVestigeContentData*> Definitions;
			Catalog->FindAll(UVestigeZoneData::AssetType, Definitions);
			ASSERT_THAT(IsFalse(Definitions.IsEmpty()));
			const UVestigeZoneData* Zone = Cast<UVestigeZoneData>(Definitions[0]);
			ASSERT_THAT(IsNotNull(Zone));

			const float NorthYaw = Zone->GetNorthYaw();
			const float EastBearing = BearingOf(0.f, NorthYaw);
			const float NorthBearing = BearingOf(-90.f, NorthYaw);
			const FString EastMessage = FString::Printf(TEXT("Facing +X reads bearing %.1f, expected 90 (east); NorthYaw is %.1f, expected -90."), EastBearing, NorthYaw);
			const FString NorthMessage = FString::Printf(TEXT("Facing -Y reads bearing %.1f, expected 0 (north); NorthYaw is %.1f, expected -90."), NorthBearing, NorthYaw);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(EastBearing, 90.f, 0.01f), *EastMessage));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(NorthBearing, 0.f, 0.01f), *NorthMessage));
		}
	};
}

#endif
