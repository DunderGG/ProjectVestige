// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "UI/VestigePromptPlacement.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigePromptPlacementTests
{
	TEST_CLASS(PromptPlacement, "Vestige")
	{
		/** Where the prompt stands over a thing of this height, its base 10 cm up. */
		static FVector AnchorOver(double Height)
		{
			const FVector Base(100.0, 200.0, 10.0);
			const FBox Bounds(Base - FVector(30.0, 40.0, 0.0), Base + FVector(30.0, 40.0, Height));
			return VestigePromptPlacement::GetAnchor(Bounds, {100.0, 180.0, 20.0});
		}

		TEST_METHOD(AThingsPromptStandsOverATallThingsBaseOrALowThingsTop)
		{
			ASSERT_THAT(IsTrue(AnchorOver(50.0).Equals(FVector(100.0, 200.0, 10.0 + 50.0 + 20.0))));
			// Exactly the tall height is still low.
			ASSERT_THAT(IsTrue(AnchorOver(100.0).Equals(FVector(100.0, 200.0, 10.0 + 100.0 + 20.0))));
			ASSERT_THAT(IsTrue(AnchorOver(101.0).Equals(FVector(100.0, 200.0, 10.0 + 180.0))));
			ASSERT_THAT(IsTrue(AnchorOver(400.0).Equals(FVector(100.0, 200.0, 10.0 + 180.0))));
		}

		TEST_METHOD(ThePromptStandsOnItsPointAndStaysInTheArea)
		{
			const FBox2D Area(FVector2D(10.0, 20.0), FVector2D(810.0, 620.0));
			const FVector2D Size(200.0, 100.0);
			const auto TopLeft = [&](double X, double Y)
			{
				return VestigePromptPlacement::GetTopLeft(FVector2D(X, Y), Size, Area);
			};
			ASSERT_THAT(IsTrue(TopLeft(400.0, 300.0).Equals(FVector2D(300.0, 200.0)), TEXT("centred on its lower edge")));
			ASSERT_THAT(IsTrue(TopLeft(-500.0, -500.0).Equals(FVector2D(10.0, 20.0)), TEXT("past the top left")));
			ASSERT_THAT(IsTrue(TopLeft(5000.0, 5000.0).Equals(FVector2D(610.0, 520.0)), TEXT("past the bottom right")));
			const FVector2D TooLarge = VestigePromptPlacement::GetTopLeft(FVector2D::ZeroVector, FVector2D(1000.0, 700.0), Area);
			ASSERT_THAT(IsTrue(TooLarge.Equals(FVector2D(-90.0, -30.0)), TEXT("a prompt larger than the area is centred on it")));
		}

		TEST_METHOD(AThingOutOfViewPutsThePromptOverTheFarmer)
		{
			const FVector2D Screen(800.0, 600.0);
			const FVector2D InView(400.0, 300.0);
			const FVector2D Anchor(400.0, 200.0);
			const FVector2D Head(350.0, 250.0);
			const auto Point = [&](TOptional<FVector2D> Center, TOptional<FVector2D> InAnchor, TOptional<FVector2D> InHead)
			{
				return VestigePromptPlacement::ChoosePoint({Center, InAnchor, InHead}, Screen);
			};
			ASSERT_THAT(IsTrue(Point(InView, Anchor, Head).Equals(Anchor), TEXT("in view")));
			// The anchor may be off the screen while the thing isn't: the area pulls the prompt back.
			const FVector2D Above(400.0, -40.0);
			ASSERT_THAT(IsTrue(Point(InView, Above, Head).Equals(Above), TEXT("anchor above the screen")));
			ASSERT_THAT(IsTrue(Point(FVector2D(900.0, 300.0), Anchor, Head).Equals(Head), TEXT("off to the side")));
			ASSERT_THAT(IsTrue(Point({}, Anchor, Head).Equals(Head), TEXT("behind the camera")));
			ASSERT_THAT(IsTrue(Point(InView, {}, Head).Equals(Head), TEXT("anchor behind the camera")));
			ASSERT_THAT(IsTrue(Point({}, {}, {}).Equals(Screen / 2.0), TEXT("nothing to stand at")));
		}
	};
}

#endif
