// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Content/FarmCropData.h"
#include "CQTest.h"
#include "Farming/FarmTileState.h"

namespace VestigeFarmGrowthPreviewTests
{
	TEST_CLASS(FarmGrowthPreview, "Vestige")
	{
		TEST_METHOD(PreviewMatchesTheActualOvernightTransition)
		{
			UFarmCropData* Crop = NewObject<UFarmCropData>();
			Crop->SetDaysToMatureForTests(2);
			Crop->SetContaminationResponseForTests({1, 2, 0}, 0, 0);
			FFarmTileState Tile;
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::NotGrowing));
			ASSERT_THAT(IsTrue(Tile.Till()));
			ASSERT_THAT(IsTrue(Tile.Plant(Crop)));
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::Dry));
			Tile.AdvanceDay(1);
			ASSERT_THAT(AreEqual(Tile.GetGrowthDays(), 0));
			ASSERT_THAT(AreEqual(Tile.GetWateredNights(), 0));

			Tile.AddWater(1, 3);
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::Grows));
			Tile.SetContamination(1, 2);
			const FFarmNextNightGrowth Partial = Tile.EvaluateNextNightGrowth();
			ASSERT_THAT(IsTrue(Partial.Result == EFarmNextNightGrowth::Partial));
			ASSERT_THAT(AreEqual(Partial.RemainingNights, 1));
			ASSERT_THAT(AreEqual(Tile.GetWateredNights(), 0));
			Tile.AdvanceDay(1);
			ASSERT_THAT(AreEqual(Tile.GetGrowthDays(), 0));
			ASSERT_THAT(AreEqual(Tile.GetWateredNights(), 1));
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::Dry));
			Tile.AdvanceDay(1);
			ASSERT_THAT(AreEqual(Tile.GetWateredNights(), 1));
			Tile.AddWater(1, 3);
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::Grows));
			Tile.AdvanceDay(1);
			ASSERT_THAT(AreEqual(Tile.GetGrowthDays(), 1));
			ASSERT_THAT(AreEqual(Tile.GetWateredNights(), 0));

			Tile.SetContamination(2, 2);
			Tile.AddWater(1, 3);
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::Blocked));
			Tile.AdvanceDay(1);
			ASSERT_THAT(AreEqual(Tile.GetGrowthDays(), 1));
			ASSERT_THAT(AreEqual(Tile.GetWateredNights(), 0));
			Tile.SetContamination(0, 2);
			Tile.AddWater(1, 3);
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::Grows));
			Tile.AdvanceDay(1);
			ASSERT_THAT(IsTrue(Tile.IsRipe()));
			ASSERT_THAT(IsTrue(Tile.EvaluateNextNightGrowth().Result == EFarmNextNightGrowth::NotGrowing));
		}
	};

}

#endif // WITH_DEV_AUTOMATION_TESTS
