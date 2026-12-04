// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "CQTest.h"
#include "UI/VestigeSettingRow.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeSettingRowTests
{
	const TCHAR* const RowWidgetPath = TEXT("/Game/Vestige/UI/WBP_SettingRow.WBP_SettingRow_C");

	/** One setting row: stepping through its options without wrapping, reporting each change once. */
	TEST_CLASS(SettingRow, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeSettingRow* Row = nullptr;
		TArray<int32> Heard;

		BEFORE_EACH()
		{
			UClass* RowClass = LoadClass<UVestigeSettingRow>(nullptr, RowWidgetPath);
			ASSERT_THAT(IsNotNull(RowClass));
			Row = CreateWidget<UVestigeSettingRow>(&Spawner.GetWorld(), RowClass);
			ASSERT_THAT(IsNotNull(Row));
			Row->OnRowChanged.AddLambda(
				[this](UVestigeSettingRow&, int32 Selected)
				{
					Heard.Add(Selected);
				});
		}

		static TArray<FText> MakeOptions(int32 Count)
		{
			TArray<FText> Options;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Options.Add(FText::AsNumber(Index));
			}
			return Options;
		}

		TEST_METHOD(AStepMovesOneOption)
		{
			Row->SetupRow(3, FText::FromString(TEXT("Label")), MakeOptions(4), 1, true);
			ASSERT_THAT(IsTrue(Row->GetRowIndex() == 3));
			ASSERT_THAT(AreEqual(Row->GetValueText().ToString(), FString(TEXT("1"))));

			Row->Step(1);

			ASSERT_THAT(IsTrue(Row->GetSelected() == 2));
			ASSERT_THAT(AreEqual(Row->GetValueText().ToString(), FString(TEXT("2"))));
			ASSERT_THAT(IsTrue(Heard.Num() == 1 && Heard[0] == 2));

			Row->Step(-1);
			Row->Step(-1);

			ASSERT_THAT(IsTrue(Row->GetSelected() == 0));
			ASSERT_THAT(IsTrue(Heard.Num() == 3 && Heard[2] == 0));
		}

		TEST_METHOD(AStepStopsAtTheEnds)
		{
			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 2, true);

			// No wrap: a step right from the last option would jump the volume from 100% to 0%.
			Row->Step(1);
			ASSERT_THAT(IsTrue(Row->GetSelected() == 2));

			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 0, true);
			Row->Step(-1);
			ASSERT_THAT(IsTrue(Row->GetSelected() == 0));
			ASSERT_THAT(IsTrue(Heard.IsEmpty()));
		}

		TEST_METHOD(AStepThatChangesNothingIsSilent)
		{
			Row->SetupRow(0, FText::FromString(TEXT("One")), MakeOptions(1), 0, true);
			Row->Step(1);
			Row->Step(-1);

			Row->SetupRow(0, FText::FromString(TEXT("None")), TArray<FText>(), 0, true);
			Row->Step(1);

			ASSERT_THAT(IsTrue(Heard.IsEmpty()));
			ASSERT_THAT(IsTrue(Row->GetSelected() == 0));
		}

		TEST_METHOD(ASelectedOptionOutOfRangeIsClamped)
		{
			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 99, true);
			ASSERT_THAT(IsTrue(Row->GetSelected() == 2));

			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), -4, true);
			ASSERT_THAT(IsTrue(Row->GetSelected() == 0));
		}

		TEST_METHOD(ADisabledRowDoesNotStep)
		{
			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 1, false);

			Row->Step(1);

			ASSERT_THAT(IsTrue(Row->GetSelected() == 1));
			ASSERT_THAT(IsTrue(Heard.IsEmpty()));
			// Disabled with SetIsEnabled, so navigation skips the row.
			ASSERT_THAT(IsFalse(Row->GetIsEnabled()));

			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 1, true);
			ASSERT_THAT(IsTrue(Row->GetIsEnabled()));
			Row->Step(1);
			ASSERT_THAT(IsTrue(Row->GetSelected() == 2));
		}

		TEST_METHOD(TheFirstOptionGreysTheDecreaseArrow)
		{
			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 0, true);

			ASSERT_THAT(IsFalse(Row->IsDecreaseArrowEnabledForTests()));
			ASSERT_THAT(IsTrue(Row->IsIncreaseArrowEnabledForTests()));
		}

		TEST_METHOD(TheLastOptionGreysTheIncreaseArrow)
		{
			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 2, true);

			ASSERT_THAT(IsTrue(Row->IsDecreaseArrowEnabledForTests()));
			ASSERT_THAT(IsFalse(Row->IsIncreaseArrowEnabledForTests()));
		}

		TEST_METHOD(AMiddleOptionLeavesBothArrowsEnabled)
		{
			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 1, true);

			ASSERT_THAT(IsTrue(Row->IsDecreaseArrowEnabledForTests()));
			ASSERT_THAT(IsTrue(Row->IsIncreaseArrowEnabledForTests()));
		}

		TEST_METHOD(SteppingToAnEndAndAwayFollowsTheArrows)
		{
			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 1, true);

			Row->Step(1);
			ASSERT_THAT(IsTrue(Row->IsDecreaseArrowEnabledForTests()));
			ASSERT_THAT(IsFalse(Row->IsIncreaseArrowEnabledForTests()));

			Row->Step(-1);
			ASSERT_THAT(IsTrue(Row->IsDecreaseArrowEnabledForTests()));
			ASSERT_THAT(IsTrue(Row->IsIncreaseArrowEnabledForTests()));

			Row->Step(-1);
			ASSERT_THAT(IsFalse(Row->IsDecreaseArrowEnabledForTests()));
			ASSERT_THAT(IsTrue(Row->IsIncreaseArrowEnabledForTests()));

			Row->Step(1);
			ASSERT_THAT(IsTrue(Row->IsDecreaseArrowEnabledForTests()));
			ASSERT_THAT(IsTrue(Row->IsIncreaseArrowEnabledForTests()));
		}

		TEST_METHOD(ADisabledRowGreysBothArrows)
		{
			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 1, false);

			ASSERT_THAT(IsFalse(Row->IsDecreaseArrowEnabledForTests()));
			ASSERT_THAT(IsFalse(Row->IsIncreaseArrowEnabledForTests()));

			// Enabled again, a middle option gets both arrows back.
			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 1, true);
			ASSERT_THAT(IsTrue(Row->IsDecreaseArrowEnabledForTests()));
			ASSERT_THAT(IsTrue(Row->IsIncreaseArrowEnabledForTests()));
		}

		TEST_METHOD(AGreyedArrowsStepGoesNowhere)
		{
			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 0, true);
			ASSERT_THAT(IsFalse(Row->IsDecreaseArrowEnabledForTests()));
			Row->Step(-1);
			ASSERT_THAT(IsTrue(Row->GetSelected() == 0));

			Row->SetupRow(0, FText::FromString(TEXT("Label")), MakeOptions(3), 2, true);
			ASSERT_THAT(IsFalse(Row->IsIncreaseArrowEnabledForTests()));
			Row->Step(1);
			ASSERT_THAT(IsTrue(Row->GetSelected() == 2));
			ASSERT_THAT(IsTrue(Heard.IsEmpty()));
		}

		TEST_METHOD(AStepClearsCustom)
		{
			Row->SetupRow(0, FText::FromString(TEXT("Quality")), MakeOptions(4), 0, true);
			Row->ShowValueOverride(FText::FromString(TEXT("Custom")));
			ASSERT_THAT(AreEqual(Row->GetValueText().ToString(), FString(TEXT("Custom"))));

			// A step that stays on the same option still ends the override: the player chose that option.
			Row->Step(-1);

			ASSERT_THAT(IsTrue(Heard.Num() == 1 && Heard[0] == 0));
			ASSERT_THAT(AreEqual(Row->GetValueText().ToString(), FString(TEXT("0"))));

			// Set up again, the override is gone too.
			Row->ShowValueOverride(FText::FromString(TEXT("Custom")));
			Row->SetupRow(0, FText::FromString(TEXT("Quality")), MakeOptions(4), 2, true);
			ASSERT_THAT(AreEqual(Row->GetValueText().ToString(), FString(TEXT("2"))));
			Row->Step(1);
			ASSERT_THAT(IsTrue(Heard.Num() == 2 && Heard[1] == 3));
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
