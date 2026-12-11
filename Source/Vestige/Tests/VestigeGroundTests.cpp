// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/FarmGrid.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "LandscapeProxy.h"
#include "Player/VestigePlayerCharacter.h"
#include "Tests/VestigeTestGame.h"

// The ground the farmer really walks on, felt through traces in an off-screen game on /Game/Maps/L_Farm (ClientContext, run with
// Tools/Verify-Vestige.ps1 -Game -Filter Vestige.Ground): the Landscape's collision exists only in a running world, so the saved-map checks
// of Vestige.Level can't see it. Lengths are centimetres.
namespace VestigeGroundTests
{
	/** How long the game gets to load the farm, spawn the farmer and make the Landscape's collision. */
	const FTimespan SetupTimeout = FTimespan::FromSeconds(30.0);

	constexpr double SampleStepFullFarm = 200.0; // One trace every 2 m over the full farm.
	constexpr double SampleStepRolls = 400.0; // One every 4 m over the whole Landscape.
	constexpr double TraceReach = 2000.0; // Traces start and end this far above and below the floor's top.
	constexpr double HeightTolerance = 1.0; // The floor's height, plus or minus 1 cm.
	constexpr double MaxSlopeDegrees = 15.0;
	constexpr double RollsAtLeast = 50.0; // Somewhere the land must rise or fall this much, or it is a flat plane.
	constexpr double EdgeInset = 1.0; // The outermost ring is sampled this far inside the heightfield, where a trace can still hit it.

	// The full farm from the grid's location, as the blockout's sheet has it (Docs/Levels/HomeFarm/README.md).
	constexpr double FullFarmMinX = -4000.0;
	constexpr double FullFarmMaxX = 6000.0;
	constexpr double FullFarmMinY = -3200.0;
	constexpr double FullFarmMaxY = 4800.0;

	/** The Landscape is 504 m on a side. */
	constexpr double LandscapeSide = 50400.0;

	/** The Index-th sample from a Landscape's corner coordinate, kept just inside the heightfield where a trace can still hit it. */
	double SampleAlong(double CornerCoordinate, int32 Index)
	{
		const double Wanted = CornerCoordinate + Index * SampleStepRolls;
		return FMath::Clamp(Wanted, CornerCoordinate + EdgeInset, CornerCoordinate + LandscapeSide - EdgeInset);
	}

	/** What the tests read from the running world: the Landscape, the grid, and traces that see only the Landscape. */
	struct FGroundFacts
	{
		const UWorld* World = nullptr;
		const ALandscapeProxy* Landscape = nullptr;
		const AFarmGrid* Grid = nullptr;
		FCollisionQueryParams Params = FCollisionQueryParams(SCENE_QUERY_STAT(VestigeGroundTest), false);

		/** Whether the game's world holds the farmer, the grid and one Landscape, and the Landscape answers a trace. */
		bool Load()
		{
			World = VestigeTestGame::FindGameWorld();
			const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
			if (!Controller || !Cast<AVestigePlayerCharacter>(Controller->GetPawn()))
			{
				return false;
			}
			Landscape = nullptr;
			Grid = nullptr;
			for (TActorIterator<AActor> It(World); It; ++It)
			{
				if (const ALandscapeProxy* Found = Cast<ALandscapeProxy>(*It))
				{
					Landscape = Found;
				}
				else
				{
					Grid = Grid ? Grid : Cast<AFarmGrid>(*It);
					// The walls, props and the farmer must not hide the ground, so only the Landscape is left to hit.
					Params.AddIgnoredActor(*It);
				}
			}
			return Landscape && Grid && HeightAt(Grid->GetActorLocation().X, Grid->GetActorLocation().Y).IsSet();
		}

		/** The height of the ground the pawn would stand on at X and Y: a pawn-channel trace straight down that hits the Landscape. */
		TOptional<double> HeightAt(double X, double Y) const
		{
			const double FloorZ = Grid->GetActorLocation().Z;
			FHitResult Hit;
			const FVector Top(X, Y, FloorZ + TraceReach);
			const FVector Bottom(X, Y, FloorZ - TraceReach);
			const bool bHit = World->LineTraceSingleByChannel(Hit, Top, Bottom, ECC_Pawn, Params);
			if (!bHit || Hit.GetActor() != Landscape)
			{
				return {};
			}
			return Hit.ImpactPoint.Z;
		}
	};

	/** The ground the farmer walks on, felt through traces. Runs only in an off-screen game. */
	TEST_CLASS_WITH_FLAGS(Ground, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		/** Waits for the farmer, the grid and the Landscape's collision of the real farm. Every method starts here. */
		void WaitForTheGround()
		{
			TestCommandBuilder.Until(
				TEXT("the farmer is on the farm and the Landscape answers a trace"),
				[]()
				{
					FGroundFacts Facts;
					return Facts.Load();
				},
				SetupTimeout);
		}

		/** A walk anywhere over the full farm is on level ground: the Landscape is as flat as the floor it replaced. */
		TEST_METHOD(TheFullFarmIsFlatUnderfoot)
		{
			WaitForTheGround();
			TestCommandBuilder.Then(
				[this]()
				{
					FGroundFacts Facts;
					ASSERT_THAT(IsTrue(Facts.Load()));
					const FVector Origin = Facts.Grid->GetActorLocation();
					int32 Probed = 0;
					for (double X = Origin.X + FullFarmMinX; X <= Origin.X + FullFarmMaxX; X += SampleStepFullFarm)
					{
						for (double Y = Origin.Y + FullFarmMinY; Y <= Origin.Y + FullFarmMaxY; Y += SampleStepFullFarm)
						{
							const TOptional<double> Height = Facts.HeightAt(X, Y);
							ASSERT_THAT(IsTrue(Height.IsSet(), *FString::Printf(TEXT("no ground at %.0f, %.0f"), X, Y)));
							ASSERT_THAT(IsTrue(FMath::Abs(Height.GetValue() - Origin.Z) <= HeightTolerance,
								*FString::Printf(TEXT("ground %.2f at %.0f, %.0f, floor %.2f"), Height.GetValue(), X, Y, Origin.Z)));
							++Probed;
						}
					}
					ASSERT_THAT(IsTrue(Probed > 2000));
				});
		}

		/** Past the full farm the land rolls but never steeply, and it comes back to ground level at the Landscape's outer edge. */
		TEST_METHOD(TheLandBeyondTheFarmRollsGentlyAndMeetsTheBorderAtGroundLevel)
		{
			WaitForTheGround();
			TestCommandBuilder.Then(
				[this]()
				{
					FGroundFacts Facts;
					ASSERT_THAT(IsTrue(Facts.Load()));
					const FVector Corner = Facts.Landscape->GetActorLocation();
					const double FloorZ = Facts.Grid->GetActorLocation().Z;
					const int32 Count = FMath::RoundToInt32(LandscapeSide / SampleStepRolls) + 1;

					TArray<double> Heights;
					Heights.Reserve(Count * Count);
					double Highest = FloorZ;
					double Lowest = FloorZ;
					for (int32 J = 0; J < Count; ++J)
					{
						for (int32 I = 0; I < Count; ++I)
						{
							const double X = SampleAlong(Corner.X, I);
							const double Y = SampleAlong(Corner.Y, J);
							const TOptional<double> Height = Facts.HeightAt(X, Y);
							ASSERT_THAT(IsTrue(Height.IsSet(), *FString::Printf(TEXT("no ground at %.0f, %.0f"), X, Y)));
							Heights.Add(Height.GetValue());
							Highest = FMath::Max(Highest, Height.GetValue());
							Lowest = FMath::Min(Lowest, Height.GetValue());
							const bool bOnTheRing = I == 0 || J == 0 || I == Count - 1 || J == Count - 1;
							if (bOnTheRing)
							{
								ASSERT_THAT(IsTrue(FMath::Abs(Height.GetValue() - FloorZ) <= HeightTolerance,
									*FString::Printf(TEXT("border ground %.2f at %.0f, %.0f"), Height.GetValue(), X, Y)));
							}
						}
					}

					const double MaxRise = SampleStepRolls * FMath::Tan(FMath::DegreesToRadians(MaxSlopeDegrees));
					for (int32 J = 0; J < Count; ++J)
					{
						for (int32 I = 0; I < Count; ++I)
						{
							const double Here = Heights[J * Count + I];
							if (I + 1 < Count)
							{
								ASSERT_THAT(IsTrue(FMath::Abs(Heights[J * Count + I + 1] - Here) <= MaxRise,
									*FString::Printf(TEXT("steep east of grid cell %d, %d"), I, J)));
							}
							if (J + 1 < Count)
							{
								ASSERT_THAT(IsTrue(FMath::Abs(Heights[(J + 1) * Count + I] - Here) <= MaxRise,
									*FString::Printf(TEXT("steep north of grid cell %d, %d"), I, J)));
							}
						}
					}
					// A flat plane would pass everything above: somewhere the land must roll.
					ASSERT_THAT(IsTrue(Highest - Lowest >= RollsAtLeast));
				});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
