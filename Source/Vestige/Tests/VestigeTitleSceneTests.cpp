// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/Image.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Tests/VestigeTestSettingsLocal.h"
#include "UI/VestigeTitleSceneWidget.h"
#include "Widgets/SWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeTitleSceneTests
{
	const TCHAR* const SceneWidgetPath = TEXT("/Game/Vestige/UI/WBP_TitleScene.WBP_TitleScene_C");
	const FName MotionParameter(TEXT("Motion"));

	/** An image of the scene that moves, and the material it draws. */
	struct FMovingImage
	{
		const TCHAR* Widget;
		const TCHAR* Material;
	};
	const FMovingImage MovingImages[] = {
		{TEXT("SceneArt"), TEXT("/Game/Vestige/UI/Title/M_Title_Scene.M_Title_Scene")},
		{TEXT("RotorArt"), TEXT("/Game/Vestige/UI/Title/M_Title_Rotor.M_Title_Rotor")},
		{TEXT("BirdsArt"), TEXT("/Game/Vestige/UI/Title/M_Title_Birds.M_Title_Birds")},
		{TEXT("GrassArt"), TEXT("/Game/Vestige/UI/Title/MI_Title_Grass.MI_Title_Grass")},
		{TEXT("FlowersArt"), TEXT("/Game/Vestige/UI/Title/MI_Title_Flowers.MI_Title_Flowers")},
	};

	/** The title's real picture, made on its own with test settings. */
	TEST_CLASS(TitleScene, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeTitleSceneWidget* Scene = nullptr;
		UVestigeTestSettingsLocal* Settings = nullptr;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			Settings = NewObject<UVestigeTestSettingsLocal>();
			ASSERT_THAT(IsNotNull(Settings));
			Settings->SetToDefaults();

			// A widget finds the player through its local player's controller.
			ASSERT_THAT(IsNotNull(GEngine));
			ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine, GEngine->LocalPlayerClass);
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.Player = LocalPlayer;
			LocalPlayer->PlayerController = &Controller;

			UClass* SceneClass = LoadClass<UVestigeTitleSceneWidget>(nullptr, SceneWidgetPath);
			ASSERT_THAT(IsNotNull(SceneClass));
			Scene = CreateWidget<UVestigeTitleSceneWidget>(&Controller, SceneClass);
			ASSERT_THAT(IsNotNull(Scene));
		}

		/** Whether there are moving parts and every one has this Motion. */
		bool EveryPartHasMotion(float Expected) const
		{
			const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Parts = Scene->GetMovingPartsForTests();
			for (const UMaterialInstanceDynamic* Part : Parts)
			{
				float Motion = -1.f;
				if (!Part->GetScalarParameterValue(MotionParameter, Motion) || Motion != Expected)
				{
					return false;
				}
			}
			return !Parts.IsEmpty();
		}

		TEST_METHOD(ItHasAWheelBirdsAndPlants)
		{
			const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Parts = Scene->GetMovingPartsForTests();
			ASSERT_THAT(IsTrue(Parts.Num() >= static_cast<int32>(UE_ARRAY_COUNT(MovingImages))));
			for (const FMovingImage& Expected : MovingImages)
			{
				const UImage* Image = Cast<UImage>(Scene->GetWidgetFromName(Expected.Widget));
				ASSERT_THAT(IsNotNull(Image, Expected.Widget));
				const UMaterialInstanceDynamic* Drawn = Cast<UMaterialInstanceDynamic>(Image->GetBrush().GetResourceObject());
				ASSERT_THAT(IsNotNull(Drawn, Expected.Widget));
				ASSERT_THAT(IsTrue(Parts.Contains(Drawn), Expected.Widget));
				ASSERT_THAT(AreEqual(Drawn->Parent->GetPathName(), FString(Expected.Material)));
			}
		}

		TEST_METHOD(TheMovingMaterialsRestByDefault)
		{
			// A part nobody drives stays at rest.
			for (const FMovingImage& Expected : MovingImages)
			{
				const UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Expected.Material);
				ASSERT_THAT(IsNotNull(Material, Expected.Material));
				float Motion = -1.f;
				ASSERT_THAT(IsTrue(Material->GetScalarParameterValue(MotionParameter, Motion), Expected.Material));
				ASSERT_THAT(IsTrue(Motion == 0.f, Expected.Material));
			}
		}

		TEST_METHOD(ReducedMotionStopsEveryMovingPart)
		{
			// Already on before the picture is first shown: no part ever moves.
			Settings->SetMotionReduced(true);
			Scene->FollowSettings(Settings);
			const TSharedRef<SWidget> Shown = Scene->TakeWidget();
			ASSERT_THAT(IsTrue(EveryPartHasMotion(0.f)));

			Settings->SetMotionReduced(false);
			ASSERT_THAT(IsTrue(EveryPartHasMotion(1.f)));

			Settings->SetMotionReduced(true);
			ASSERT_THAT(IsTrue(EveryPartHasMotion(0.f)));
		}

		TEST_METHOD(WithoutSettingsThePictureStandsStill)
		{
			Scene->FollowSettings(Settings);
			ASSERT_THAT(IsTrue(EveryPartHasMotion(1.f)));

			Scene->FollowSettings(nullptr);
			ASSERT_THAT(IsTrue(EveryPartHasMotion(0.f)));

			// And it no longer follows the old ones.
			Settings->SetMotionReduced(true);
			Settings->SetMotionReduced(false);
			ASSERT_THAT(IsTrue(EveryPartHasMotion(0.f)));
		}

		TEST_METHOD(ADestroyedSceneStopsFollowing)
		{
			Scene->FollowSettings(Settings);
			TSharedPtr<SWidget> Shown = Scene->TakeWidget();
			ASSERT_THAT(IsTrue(EveryPartHasMotion(1.f)));

			// Releasing the Slate widget destructs the widget, as removing it from the screen does.
			Shown.Reset();
			Settings->SetMotionReduced(true);

			ASSERT_THAT(IsTrue(EveryPartHasMotion(1.f)));
		}
	};
} // namespace VestigeTitleSceneTests

#endif // WITH_DEV_AUTOMATION_TESTS
