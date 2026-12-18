// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Content/FarmCropData.h"
#include "CQTest.h"
#include "Farming/FarmTileState.h"
#include "Tests/VestigeTestTargetCard.h"
#include "UI/VestigeGrowthMeterWidget.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeTargetCardPresenter.h"
#include "UI/VestigeTargetCardView.h"

namespace VestigeGrowthMeterTests
{
	TEST_CLASS(GrowthMeter, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeGrowthMeterWidget* Meter = nullptr;

		BEFORE_EACH()
		{
			UClass* MeterClass = LoadClass<UVestigeGrowthMeterWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_GrowthMeter.WBP_GrowthMeter_C"));
			ASSERT_THAT(IsNotNull(MeterClass));
			Meter = CreateWidget<UVestigeGrowthMeterWidget>(&Spawner.GetWorld(), MeterClass);
			ASSERT_THAT(IsNotNull(Meter));
		}

		UHorizontalBox* GetRow() const { return Cast<UHorizontalBox>(Meter->GetWidgetFromName(TEXT("SegmentRow"))); }

		UProgressBar* GetBar() const { return Cast<UProgressBar>(Meter->GetWidgetFromName(TEXT("GrowthBar"))); }

		UImage* GetSegment(int32 Index) const { return Cast<UImage>(GetRow()->GetChildAt(Index)); }

		bool SameLook(const UImage* A, const UImage* B) const
		{
			return A->GetBrush().GetResourceObject() == B->GetBrush().GetResourceObject()
				&& A->GetBrush().TintColor.GetSpecifiedColor() == B->GetBrush().TintColor.GetSpecifiedColor();
		}

		int32 CountShown() const
		{
			int32 Shown = 0;
			for (int32 Index = 0; Index < GetRow()->GetChildrenCount(); ++Index)
			{
				Shown += GetSegment(Index)->GetVisibility() != ESlateVisibility::Collapsed ? 1 : 0;
			}
			return Shown;
		}

		TEST_METHOD(TheMeterHasTwelveSegments)
		{
			// A design rule: a crop of up to 12 days shows one segment per day.
			constexpr int32 DesignedSegments = 12;
			ASSERT_THAT(AreEqual(Meter->GetSegmentCount(), DesignedSegments));
			for (int32 Index = 0; Index < DesignedSegments; ++Index)
			{
				ASSERT_THAT(IsNotNull(GetSegment(Index)));
			}
		}

		TEST_METHOD(OneSegmentPerGrowthDay)
		{
			Meter->SetGrowth(2, 3);
			ASSERT_THAT(IsTrue(Meter->GetVisibility() != ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(GetBar()->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(AreEqual(CountShown(), 3));
			ASSERT_THAT(IsTrue(SameLook(GetSegment(0), GetSegment(1))));
			ASSERT_THAT(IsFalse(SameLook(GetSegment(1), GetSegment(2))));
			// A day later all three are filled; a ripe crop is full.
			Meter->SetGrowth(3, 3);
			ASSERT_THAT(IsTrue(SameLook(GetSegment(0), GetSegment(2))));
			// Days beyond the crop's own count are clamped.
			Meter->SetGrowth(9, 3);
			ASSERT_THAT(AreEqual(CountShown(), 3));
			ASSERT_THAT(IsTrue(SameLook(GetSegment(0), GetSegment(2))));
			// A shorter crop afterwards hides the extra segments again.
			Meter->SetGrowth(0, 2);
			ASSERT_THAT(AreEqual(CountShown(), 2));
			ASSERT_THAT(IsTrue(SameLook(GetSegment(0), GetSegment(1))));
		}

		TEST_METHOD(MoreDaysThanSegmentsUseOneBar)
		{
			Meter->SetGrowth(6, Meter->GetSegmentCount() + 8);
			ASSERT_THAT(IsTrue(GetRow()->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(GetBar()->GetVisibility() != ESlateVisibility::Collapsed));
			ASSERT_THAT(IsNear(GetBar()->GetPercent(), 6.f / (Meter->GetSegmentCount() + 8), 0.001f));
			// Exactly the segment count still uses segments.
			Meter->SetGrowth(1, Meter->GetSegmentCount());
			ASSERT_THAT(IsTrue(GetRow()->GetVisibility() != ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(GetBar()->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(NoCropHidesTheMeter)
		{
			Meter->SetGrowth(2, 3);
			Meter->SetGrowth(0, 0);
			ASSERT_THAT(IsTrue(Meter->GetVisibility() == ESlateVisibility::Collapsed));
			Meter->SetGrowth(2, 3);
			ASSERT_THAT(IsTrue(Meter->GetVisibility() != ESlateVisibility::Collapsed));
			Meter->SetGrowth(1, -4);
			ASSERT_THAT(IsTrue(Meter->GetVisibility() == ESlateVisibility::Collapsed));
		}
	};

	TEST_CLASS(HudTargetMeter, "Vestige")
	{
		FActorTestSpawner Spawner;

		static UFarmCropData* MakeCrop(int32 DaysToMature)
		{
			UFarmCropData* Crop = NewObject<UFarmCropData>();
			Crop->SetDaysToMatureForTests(DaysToMature);
			return Crop;
		}

		TEST_METHOD(AGrowingCropFillsTheViewByItsDays)
		{
			FFarmTileState Tile;
			Tile.Till();
			Tile.Plant(MakeCrop(3));
			FVestigeTargetCardView View;
			FVestigeTargetCardPresenter::FormatTile(Tile, View);
			ASSERT_THAT(AreEqual(View.GrowthDays, 0));
			ASSERT_THAT(AreEqual(View.GrowthDaysToMature, 3));
			Tile.AddWater(1, 3);
			Tile.AdvanceDay(1);
			FVestigeTargetCardPresenter::FormatTile(Tile, View);
			ASSERT_THAT(AreEqual(View.GrowthDays, Tile.GetGrowthDays()));
			ASSERT_THAT(AreEqual(View.GrowthDaysToMature, 3));
			ASSERT_THAT(IsTrue(View.GrowthDays > 0 && View.GrowthDays < 3));
		}

		TEST_METHOD(ARipeCropShowsAFullMeter)
		{
			FFarmTileState Tile;
			Tile.Till();
			Tile.Plant(MakeCrop(2));
			for (int32 Night = 0; Night < 4 && !Tile.IsRipe(); ++Night)
			{
				Tile.AddWater(1, 3);
				Tile.AdvanceDay(1);
			}
			ASSERT_THAT(IsTrue(Tile.IsRipe()));
			FVestigeTargetCardView View;
			FVestigeTargetCardPresenter::FormatTile(Tile, View);
			ASSERT_THAT(AreEqual(View.GrowthDays, 2));
			ASSERT_THAT(AreEqual(View.GrowthDaysToMature, 2));
		}

		TEST_METHOD(WitheredOrEmptySoilHasNoMeter)
		{
			FFarmTileState Tile;
			FVestigeTargetCardView View;
			FVestigeTargetCardPresenter::FormatTile(Tile, View);
			ASSERT_THAT(AreEqual(View.GrowthDaysToMature, 0));
			Tile.Till();
			FVestigeTargetCardPresenter::FormatTile(Tile, View);
			ASSERT_THAT(AreEqual(View.GrowthDaysToMature, 0));
			Tile.Plant(MakeCrop(3));
			ASSERT_THAT(IsTrue(Tile.Wither()));
			FVestigeTargetCardPresenter::FormatTile(Tile, View);
			ASSERT_THAT(AreEqual(View.GrowthDays, 0));
			ASSERT_THAT(AreEqual(View.GrowthDaysToMature, 0));
		}

		TEST_METHOD(TheTargetCardMeterFollowsTheView)
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(HudClass));
			UVestigeHudWidget* Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Hud));
			UVestigeGrowthMeterWidget* Meter = Cast<UVestigeGrowthMeterWidget>(VestigeTestTargetCard::FindPart(Hud, TEXT("GrowthMeter")));
			ASSERT_THAT(IsNotNull(Meter));
			FVestigeTargetCardView View;
			View.Name = FText::FromString(TEXT("Crop"));
			View.GrowthDays = 1;
			View.GrowthDaysToMature = 3;
			Hud->SetTargetCard(View);
			ASSERT_THAT(IsTrue(Meter->GetVisibility() != ESlateVisibility::Collapsed));
			View.GrowthDaysToMature = 0;
			Hud->SetTargetCard(View);
			ASSERT_THAT(IsTrue(Meter->GetVisibility() == ESlateVisibility::Collapsed));
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
