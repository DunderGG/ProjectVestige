// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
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

		TEST_METHOD(EmptyDetailsAreFilledIn)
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
			ASSERT_THAT(AreEqual(View->Details.ToString(), FString(TEXT("No further details."))));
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
			ASSERT_THAT(AreEqual(View->Details.ToString(), FString(TEXT("No further details."))));
		}

		TEST_METHOD(NothingTargetedGivesNoView)
		{
			ASSERT_THAT(IsFalse(FVestigeTargetCardPresenter().Present(FVestigeTargetCardTarget()).IsSet()));
		}
	};
}

#endif
