// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include <limits>

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/ActorTestSpawner.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeZoneData.h"
#include "CQTest.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Tests/VestigeTestGame.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeHudWidget.h"
#include "UnrealClient.h"

namespace VestigeCompassTests
{
	bool HasCompassLampSlot(const UWidget* Lamp, const UCanvasPanel* Root, bool bRightEdge)
	{
		const UCanvasPanelSlot* Slot = Lamp ? Cast<UCanvasPanelSlot>(Lamp->Slot) : nullptr;
		if (!Slot || Lamp->GetParent() != Root)
		{
			return false;
		}

		const float Edge = bRightEdge ? 1.f : 0.f;
		const FVector2D ExpectedAnchor(Edge, 0.5f);
		const FVector2D ExpectedAlignment(Edge, 0.5f);
		const FMargin Offsets = Slot->GetOffsets();
		return Slot->GetAnchors().Minimum.Equals(ExpectedAnchor, 0.01f) && Slot->GetAnchors().Maximum.Equals(ExpectedAnchor, 0.01f)
			&& Slot->GetAlignment().Equals(ExpectedAlignment, 0.01f) && FMath::IsNearlyEqual(Offsets.Left, bRightEdge ? -12.f : 12.f, 0.01f)
			&& FMath::IsNearlyEqual(Offsets.Top, -36.f, 0.01f) && FMath::IsNearlyEqual(Offsets.Right, 24.f, 0.01f)
			&& FMath::IsNearlyEqual(Offsets.Bottom, 72.f, 0.01f);
	}

	bool HasZOrder(const UWidget* Widget, int32 ExpectedZOrder)
	{
		const UCanvasPanelSlot* Slot = Widget ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr;
		return Slot && Slot->GetZOrder() == ExpectedZOrder;
	}

	TEST_CLASS(Compass, "Vestige")
	{
		TEST_METHOD(BearingsWrapAcrossNorth)
		{
			ASSERT_THAT(IsNear(UVestigeCompassWidget::RelativeBearing(0.f, 360.f), 0.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(UVestigeCompassWidget::RelativeBearing(1.f, 359.f), 2.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(UVestigeCompassWidget::RelativeBearing(359.f, 1.f), -2.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(UVestigeCompassWidget::RelativeBearing(180.f, 0.f), -180.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(UVestigeCompassWidget::RelativeBearing(720.f, -1.f), 1.f, UE_KINDA_SMALL_NUMBER));
		}

		TEST_METHOD(ViewYawIgnoresPitchAndRoll)
		{
			ASSERT_THAT(IsNear(UVestigeCompassWidget::GetViewYaw(FRotator(0.f, 42.f, 0.f)), 42.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(UVestigeCompassWidget::GetViewYaw(FRotator(-60.f, 42.f, 35.f)), 42.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(UVestigeCompassWidget::GetViewYaw(FRotator(75.f, -17.f, -80.f)), -17.f, UE_KINDA_SMALL_NUMBER));
		}
		FActorTestSpawner Spawner;
		UVestigeCompassWidget* CompassWidget = nullptr;
		TSharedPtr<SWidget> SlateWidget;

		void MakeCompass()
		{
			UClass* CompassClass = LoadClass<UVestigeCompassWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Compass.WBP_Compass_C"));
			ASSERT_THAT(IsNotNull(CompassClass));
			CompassWidget = CreateWidget<UVestigeCompassWidget>(&Spawner.GetWorld(), CompassClass);
			ASSERT_THAT(IsNotNull(CompassWidget));
			SlateWidget = CompassWidget->TakeWidget();
		}

		TEST_METHOD(ViewportInsetsAndLampRailsStaySeparated)
		{
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			const UCanvasPanel* Root = Cast<UCanvasPanel>(CompassWidget->GetWidgetFromName(TEXT("CompassRoot")));
			const UCanvasPanel* Viewport = Cast<UCanvasPanel>(CompassWidget->GetWidgetFromName(TEXT("CompassViewport")));
			const UImage* Frame = Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("CompassFrame")));
			const UTextBlock* North = Cast<UTextBlock>(CompassWidget->GetWidgetFromName(TEXT("DirectionN")));
			ASSERT_THAT(IsTrue(Root && Viewport && Frame));
			ASSERT_THAT(IsNotNull(North));

			const UCanvasPanelSlot* FrameSlot = Cast<UCanvasPanelSlot>(Frame->Slot);
			const UCanvasPanelSlot* ViewportSlot = Cast<UCanvasPanelSlot>(Viewport->Slot);
			ASSERT_THAT(IsTrue(FrameSlot && ViewportSlot));
			ASSERT_THAT(IsTrue(Frame->GetParent() == Root && Viewport->GetParent() == Root));
			ASSERT_THAT(IsTrue(FrameSlot->GetAnchors().Minimum.Equals(FVector2D(0.f, 0.f), 0.01f)));
			ASSERT_THAT(IsTrue(FrameSlot->GetAnchors().Maximum.Equals(FVector2D(1.f, 1.f), 0.01f)));
			ASSERT_THAT(IsTrue(ViewportSlot->GetAnchors().Minimum.Equals(FVector2D(0.f, 0.f), 0.01f)));
			ASSERT_THAT(IsTrue(ViewportSlot->GetAnchors().Maximum.Equals(FVector2D(1.f, 1.f), 0.01f)));
			const FMargin ViewportInsets = ViewportSlot->GetOffsets();
			ASSERT_THAT(IsNear(ViewportInsets.Left, 44.f, 0.01f));
			ASSERT_THAT(IsNear(ViewportInsets.Top, 16.f, 0.01f));
			ASSERT_THAT(IsNear(ViewportInsets.Right, 44.f, 0.01f));
			ASSERT_THAT(IsNear(ViewportInsets.Bottom, 12.f, 0.01f));
			ASSERT_THAT(IsTrue(Viewport->GetClipping() == EWidgetClipping::ClipToBounds));
			ASSERT_THAT(IsTrue(HasZOrder(Frame, -1)));
			ASSERT_THAT(IsTrue(HasZOrder(Viewport, 0)));
			const UCanvasPanelSlot* NorthSlot = Cast<UCanvasPanelSlot>(North->Slot);
			ASSERT_THAT(IsNotNull(NorthSlot));
			ASSERT_THAT(IsTrue(North->GetParent() == Viewport));
			ASSERT_THAT(IsTrue(NorthSlot->GetAnchors().Minimum.Equals(FVector2D(0.f, 0.f), 0.01f)));
			ASSERT_THAT(IsTrue(NorthSlot->GetAnchors().Maximum.Equals(FVector2D(0.f, 0.f), 0.01f)));
			ASSERT_THAT(IsTrue(NorthSlot->GetAlignment().Equals(FVector2D(0.5f, 0.f), 0.01f)));
			ASSERT_THAT(IsNear(NorthSlot->GetOffsets().Top, 20.f, 0.01f));
			ASSERT_THAT(IsNear(NorthSlot->GetOffsets().Bottom, 24.f, 0.01f));

			const UImage* LeftBezel = Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("LeftFrameLampBezel")));
			const UImage* LeftGlow = Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("LeftFrameLampGlow")));
			const UImage* RightBezel = Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("RightFrameLampBezel")));
			const UImage* RightGlow = Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("RightFrameLampGlow")));
			ASSERT_THAT(IsTrue(LeftBezel && LeftGlow && RightBezel && RightGlow));
			ASSERT_THAT(IsTrue(HasCompassLampSlot(LeftBezel, Root, false)));
			ASSERT_THAT(IsTrue(HasCompassLampSlot(LeftGlow, Root, false)));
			ASSERT_THAT(IsTrue(HasCompassLampSlot(RightBezel, Root, true)));
			ASSERT_THAT(IsTrue(HasCompassLampSlot(RightGlow, Root, true)));
			for (const UWidget* Bezel : {static_cast<const UWidget*>(LeftBezel), static_cast<const UWidget*>(RightBezel)})
			{
				ASSERT_THAT(IsTrue(HasZOrder(Bezel, 1)));
			}
			for (const UWidget* Glow : {static_cast<const UWidget*>(LeftGlow), static_cast<const UWidget*>(RightGlow)})
			{
				ASSERT_THAT(IsTrue(HasZOrder(Glow, 2)));
			}

			// The clipped viewport starts 8 units beyond each 12..36-unit lamp footprint.
			const UCanvasPanelSlot* LeftLampSlot = Cast<UCanvasPanelSlot>(LeftBezel->Slot);
			const UCanvasPanelSlot* RightLampSlot = Cast<UCanvasPanelSlot>(RightBezel->Slot);
			ASSERT_THAT(IsNotNull(LeftLampSlot));
			ASSERT_THAT(IsNotNull(RightLampSlot));
			ASSERT_THAT(IsNear(ViewportInsets.Left - (LeftLampSlot->GetOffsets().Left + LeftLampSlot->GetOffsets().Right), 8.f, 0.01f));
			ASSERT_THAT(IsNear(ViewportInsets.Right - (-RightLampSlot->GetOffsets().Left + RightLampSlot->GetOffsets().Right), 8.f, 0.01f));
		}

		TEST_METHOD(MarkerAndLabelsFollowTheViewOnTheClippedBand)
		{
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			const UCanvasPanel* Viewport = Cast<UCanvasPanel>(CompassWidget->GetWidgetFromName(TEXT("CompassViewport")));
			const UImage* Marker = Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("HeadingMarker")));
			const UTextBlock* North = Cast<UTextBlock>(CompassWidget->GetWidgetFromName(TEXT("DirectionN")));
			const UTextBlock* East = Cast<UTextBlock>(CompassWidget->GetWidgetFromName(TEXT("DirectionE")));
			const UImage* Panorama = Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("PanoramaA")));
			ASSERT_THAT(IsNotNull(Viewport));
			ASSERT_THAT(IsNotNull(Marker));
			ASSERT_THAT(IsNotNull(North));
			ASSERT_THAT(IsNotNull(East));
			ASSERT_THAT(IsNotNull(Panorama));
			ASSERT_THAT(IsNotNull(Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("PanoramaB")))));
			ASSERT_THAT(IsTrue(Viewport->GetClipping() == EWidgetClipping::ClipToBounds));
			UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(Marker->Slot);
			UCanvasPanelSlot* NorthSlot = Cast<UCanvasPanelSlot>(North->Slot);
			UCanvasPanelSlot* EastSlot = Cast<UCanvasPanelSlot>(East->Slot);
			UCanvasPanelSlot* PanoramaSlot = Cast<UCanvasPanelSlot>(Panorama->Slot);
			ASSERT_THAT(IsNotNull(MarkerSlot));
			ASSERT_THAT(IsNotNull(NorthSlot));
			ASSERT_THAT(IsNotNull(EastSlot));
			ASSERT_THAT(IsNotNull(PanoramaSlot));
			const FAnchors PanoramaAnchors = PanoramaSlot->GetAnchors();
			ASSERT_THAT(IsTrue(PanoramaAnchors.Minimum.Equals(FVector2D(0.f, 0.f), 0.01f)));
			ASSERT_THAT(IsTrue(PanoramaAnchors.Maximum.Equals(FVector2D(0.f, 1.f), 0.01f)));

			CompassWidget->SetView(-1.f, 960.f, 1920.f, 960.f);
			const FMargin Before = PanoramaSlot->GetOffsets();
			CompassWidget->SetView(0.f, 960.f, 1920.f, 960.f);
			const FMargin After = PanoramaSlot->GetOffsets();
			const float Travel = FMath::Fmod(Before.Left - After.Left + Before.Right, Before.Right);
			ASSERT_THAT(IsNear(Travel, Before.Right / 360.f, 0.1f));
			ASSERT_THAT(IsNear(MarkerSlot->GetPosition().X, 436.0, 0.1));
			ASSERT_THAT(IsNear(NorthSlot->GetPosition().X, 436.0, 0.1));
			ASSERT_THAT(IsNear(MarkerSlot->GetPosition().X + 44.0, 960.0 - (1920.0 - 960.0) / 2.0, 0.1));
			ASSERT_THAT(IsNear(PanoramaSlot->GetOffsets().Top, 53.f, 0.01f));
			ASSERT_THAT(IsNear(PanoramaSlot->GetOffsets().Bottom, 0.f, 0.01f));
			const UImage* PanoramaB = Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("PanoramaB")));
			ASSERT_THAT(IsNotNull(PanoramaB));
			const UCanvasPanelSlot* PanoramaBSlot = Cast<UCanvasPanelSlot>(PanoramaB->Slot);
			ASSERT_THAT(IsNotNull(PanoramaBSlot));
			ASSERT_THAT(IsTrue(PanoramaBSlot->GetAnchors().Minimum.Equals(FVector2D(0.f, 0.f), 0.01f)));
			ASSERT_THAT(IsTrue(PanoramaBSlot->GetAnchors().Maximum.Equals(FVector2D(0.f, 1.f), 0.01f)));
			ASSERT_THAT(IsNear(PanoramaBSlot->GetOffsets().Top, 53.f, 0.01f));
			ASSERT_THAT(IsNear(PanoramaBSlot->GetOffsets().Bottom, 0.f, 0.01f));

			CompassWidget->SetView(90.f, 1000.f, 1920.f, 960.f);
			ASSERT_THAT(IsNear(MarkerSlot->GetPosition().X, 476.0, 0.1));
			ASSERT_THAT(IsNear(EastSlot->GetPosition().X, 476.0, 0.1));
			ASSERT_THAT(IsTrue(NorthSlot->GetPosition().X < 0.f));
			ASSERT_THAT(IsNear(PanoramaSlot->GetOffsets().Top, 53.f, 0.01f));
			ASSERT_THAT(IsNear(PanoramaSlot->GetOffsets().Bottom, 0.f, 0.01f));
			ASSERT_THAT(IsNear(PanoramaBSlot->GetOffsets().Top, 53.f, 0.01f));
			ASSERT_THAT(IsNear(PanoramaBSlot->GetOffsets().Bottom, 0.f, 0.01f));

			constexpr float FrameWidth = 960.f;
			constexpr double ViewportWidth = static_cast<double>(FrameWidth) - 2.0 * 44.0;
			CompassWidget->SetView(60.f, 960.f, 1920.f, FrameWidth);
			ASSERT_THAT(IsNear(NorthSlot->GetPosition().X, 0.0, 0.1));
			CompassWidget->SetView(-60.f, 960.f, 1920.f, FrameWidth);
			ASSERT_THAT(IsNear(NorthSlot->GetPosition().X, ViewportWidth, 0.1));
		}

		TEST_METHOD(CompassRecoversWhenViewBecomesAvailable)
		{
			Spawner.InitializeGameSubsystems();
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			TArray<const UVestigeContentData*> Definitions;
			Catalog->FindAll(UVestigeZoneData::AssetType, Definitions);
			ASSERT_THAT(IsFalse(Definitions.IsEmpty()));
			const UVestigeZoneData* Zone = Cast<UVestigeZoneData>(Definitions[0]);
			ASSERT_THAT(IsNotNull(Zone));
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			UImage* LeftLamp = Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("LeftFrameLampGlow")));
			UImage* RightLamp = Cast<UImage>(CompassWidget->GetWidgetFromName(TEXT("RightFrameLampGlow")));
			ASSERT_THAT(IsTrue(LeftLamp && RightLamp));
			ASSERT_THAT(IsTrue(LeftLamp->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(RightLamp->GetVisibility() == ESlateVisibility::Collapsed));
			CompassWidget->SetZone(Zone);
			CompassWidget->SetView(Zone->GetNorthYaw(), 960.f, 1920.f, 960.f);
			CompassWidget->SetAvailable(true);
			TestCommandBuilder
				.Until(
					TEXT("the compass loads its panorama"),
					[this]()
					{
						return CompassWidget->GetVisibility() == ESlateVisibility::HitTestInvisible;
					},
					FTimespan::FromSeconds(15.0))
				.Then(
					[this, LeftLamp, RightLamp]()
					{
						ASSERT_THAT(IsTrue(LeftLamp->GetVisibility() == ESlateVisibility::HitTestInvisible));
						ASSERT_THAT(IsTrue(RightLamp->GetVisibility() == ESlateVisibility::HitTestInvisible));
						CompassWidget->SetAvailable(false);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::Collapsed));
						ASSERT_THAT(IsTrue(LeftLamp->GetVisibility() == ESlateVisibility::Collapsed));
						ASSERT_THAT(IsTrue(RightLamp->GetVisibility() == ESlateVisibility::Collapsed));
						CompassWidget->SetAvailable(true);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::HitTestInvisible));
						ASSERT_THAT(IsTrue(LeftLamp->GetVisibility() == ESlateVisibility::HitTestInvisible));
						ASSERT_THAT(IsTrue(RightLamp->GetVisibility() == ESlateVisibility::HitTestInvisible));
						CompassWidget->SetView(0.f, 0.f, 0.f, 0.f);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::Collapsed));
						CompassWidget->SetView(0.f, 960.f, 1920.f, 0.f);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::Collapsed));
						CompassWidget->SetView(0.f, 960.f, 1920.f, -1.f);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::Collapsed));
						CompassWidget->SetView(0.f, 960.f, 1920.f, 2000.f);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::Collapsed));
						CompassWidget->SetView(0.f, 960.f, 1920.f, std::numeric_limits<float>::quiet_NaN());
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::Collapsed));
						CompassWidget->SetView(0.f, 960.f, 1920.f, 960.f);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::HitTestInvisible));
					});
		}

		TEST_METHOD(ChangingFrameWidthKeepsBearingsOnThePlayerProjection)
		{
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			UWidget* Marker = CompassWidget->GetWidgetFromName(TEXT("HeadingMarker"));
			UWidget* North = CompassWidget->GetWidgetFromName(TEXT("DirectionN"));
			UWidget* NorthEast = CompassWidget->GetWidgetFromName(TEXT("DirectionNE"));
			UWidget* Panorama = CompassWidget->GetWidgetFromName(TEXT("PanoramaA"));
			UCanvasPanelSlot* MarkerSlot = Marker ? Cast<UCanvasPanelSlot>(Marker->Slot) : nullptr;
			UCanvasPanelSlot* NorthSlot = North ? Cast<UCanvasPanelSlot>(North->Slot) : nullptr;
			UCanvasPanelSlot* NorthEastSlot = NorthEast ? Cast<UCanvasPanelSlot>(NorthEast->Slot) : nullptr;
			UCanvasPanelSlot* PanoramaSlot = Panorama ? Cast<UCanvasPanelSlot>(Panorama->Slot) : nullptr;
			ASSERT_THAT(IsTrue(MarkerSlot && NorthSlot && NorthEastSlot && PanoramaSlot));

			// A 60% UI uses a narrower physical frame while its marker still projects onto the player.
			CompassWidget->SetView(0.f, 1640.f, 3200.f, 960.f);
			ASSERT_THAT(IsNear(MarkerSlot->GetPosition().X, 476.0, 0.1));
			ASSERT_THAT(IsNear(NorthSlot->GetPosition().X, 476.0, 0.1));
			ASSERT_THAT(IsNear(NorthEastSlot->GetPosition().X, 803.0, 0.1));
			ASSERT_THAT(IsNear(MarkerSlot->GetPosition().X + 44.0, 1640.0 - (3200.0 - 960.0) / 2.0, 0.1));
			ASSERT_THAT(IsNear(PanoramaSlot->GetOffsets().Right, 2616.f, 0.1f));

			// A frame-width-only change must invalidate the cached view.
			CompassWidget->SetView(0.f, 1640.f, 3200.f, 600.f);
			ASSERT_THAT(IsNear(MarkerSlot->GetPosition().X, 296.0, 0.1));
			ASSERT_THAT(IsNear(NorthSlot->GetPosition().X, 296.0, 0.1));
			ASSERT_THAT(IsNear(NorthEastSlot->GetPosition().X, 488.0, 0.1));
			ASSERT_THAT(IsNear(PanoramaSlot->GetOffsets().Right, 1536.f, 0.1f));
			CompassWidget->SetView(0.f, 300.f, 3200.f, 600.f);
			ASSERT_THAT(IsNear(MarkerSlot->GetPosition().X, -1044.0, 0.1));
		}
		TEST_METHOD(LabelsShareTheWorldBearingAxis)
		{
			ASSERT_THAT(IsNear(UVestigeCompassWidget::DirectionYaw(30.f, 0), 30.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(UVestigeCompassWidget::DirectionYaw(30.f, 1), 75.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(UVestigeCompassWidget::DirectionYaw(30.f, 7), 345.f, UE_KINDA_SMALL_NUMBER));
			const float East = UVestigeCompassWidget::DirectionYaw(30.f, 2);
			ASSERT_THAT(IsNear(UVestigeCompassWidget::RelativeBearing(East, 30.f), 90.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(UVestigeCompassWidget::RelativeBearing(East, 75.f), 45.f, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(UVestigeCompassWidget::RelativeBearing(East, 120.f), 0.f, UE_KINDA_SMALL_NUMBER));
		}
	};

	UVestigeHudWidget* FindActiveHud()
	{
		UWorld* World = VestigeTestGame::FindGameWorld();
		if (!World)
		{
			return nullptr;
		}
		TArray<UUserWidget*> Widgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UVestigeHudWidget::StaticClass(), false);
		for (UUserWidget* Widget : Widgets)
		{
			if (UVestigeHudWidget* Hud = Cast<UVestigeHudWidget>(Widget); Hud && Hud->IsActivated())
			{
				return Hud;
			}
		}
		return nullptr;
	}

	/** Opt-in live captures used to inspect the clipped labels at both compass bearing limits. */
	TEST_CLASS_WITH_FLAGS(CompassLayoutCapture, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		TWeakObjectPtr<APlayerController> Controller;
		FRotator OriginalControlRotation = FRotator::ZeroRotator;
		float NorthYaw = 0.f;
		float DesiredYaw = 0.f;
		double ChangedAt = 0.0;
		FString CapturePath;

		AFTER_EACH()
		{
			if (APlayerController* Local = Controller.Get())
			{
				Local->SetControlRotation(OriginalControlRotation);
			}
			Controller.Reset();
		}

		void CaptureExtremeBearing(float Offset, const FString& Name)
		{
			TestCommandBuilder
				.Then(
					[this, Offset, Name]()
					{
						APlayerController* Local = Controller.Get();
						ASSERT_THAT(IsTrue(Local && Local->PlayerCameraManager));
						const float ViewYaw = Local->PlayerCameraManager->GetCameraRotation().Yaw;
						DesiredYaw = FRotator::NormalizeAxis(NorthYaw + Offset);
						FRotator Control = Local->GetControlRotation();
						Control.Yaw += FMath::FindDeltaAngleDegrees(ViewYaw, DesiredYaw);
						Local->SetControlRotation(Control);
						ChangedAt = FPlatformTime::Seconds();
						const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
						IFileManager::Get().MakeDirectory(*Directory, true);
						UWorld* World = VestigeTestGame::FindGameWorld();
						UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
						ASSERT_THAT(IsTrue(Viewport && Viewport->Viewport));
						const FIntPoint Size = Viewport->Viewport->GetSizeXY();
						CapturePath = Directory / FString::Printf(TEXT("CompassLayout_%dx%d_%s.png"), Size.X, Size.Y, *Name);
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*CapturePath)));
					})
				.Until(
					TEXT("the camera reaches the requested compass edge and settles"),
					[this]()
					{
						const APlayerController* Local = Controller.Get();
						return Local && Local->PlayerCameraManager && FPlatformTime::Seconds() - ChangedAt >= 3.0
							&& FMath::Abs(FMath::FindDeltaAngleDegrees(Local->PlayerCameraManager->GetCameraRotation().Yaw, DesiredYaw))
							< 1.f;
					},
					FTimespan::FromSeconds(15.0))
				.Then(
					[this]()
					{
						FScreenshotRequest::RequestScreenshot(CapturePath, true, false);
					})
				.Until(
					TEXT("the compass edge screenshot is written"),
					[this]()
					{
						return IFileManager::Get().FileExists(*CapturePath);
					},
					FTimespan::FromSeconds(15.0))
				.Then(
					[this]()
					{
						UE_LOG(LogTemp, Display, TEXT("Compass edge capture written to %s"), *CapturePath);
					});
		}

		TEST_METHOD(CapturesWorstCaseLeftAndRightBearingClearance)
		{
			if (!FParse::Param(FCommandLine::Get(), TEXT("CompassLayoutCapture")))
			{
				return;
			}
			TestCommandBuilder
				.Until(
					TEXT("the local HUD and compass artwork are ready"),
					[]()
					{
						UWorld* World = VestigeTestGame::FindGameWorld();
						APlayerController* Local = World ? World->GetFirstPlayerController() : nullptr;
						const AVestigeHUD* Hud = Local ? Cast<AVestigeHUD>(Local->GetHUD()) : nullptr;
						UVestigeHudWidget* HudWidget = FindActiveHud();
						const UImage* Vignette = HudWidget ? Cast<UImage>(HudWidget->GetWidgetFromName(TEXT("ZoneVignette"))) : nullptr;
						return Local && Local->GetLocalPlayer() && Local->PlayerCameraManager && Hud && Hud->GetZoneData() && Vignette
							&& Vignette->GetVisibility() != ESlateVisibility::Collapsed;
					},
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						UWorld* World = VestigeTestGame::FindGameWorld();
						APlayerController* Local = World ? World->GetFirstPlayerController() : nullptr;
						ASSERT_THAT(IsNotNull(Local));
						const AVestigeHUD* Hud = Cast<AVestigeHUD>(Local->GetHUD());
						ASSERT_THAT(IsTrue(Hud && Hud->GetZoneData()));
						UVestigeHudWidget* HudWidget = FindActiveHud();
						ASSERT_THAT(IsNotNull(HudWidget));
						UImage* TargetGlow = Cast<UImage>(HudWidget->GetWidgetFromName(TEXT("TargetFrameLampGlow")));
						ASSERT_THAT(IsNotNull(TargetGlow));
						UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
						ASSERT_THAT(IsTrue(Viewport && Viewport->Viewport));
						const FIntPoint ViewportSize = Viewport->Viewport->GetSizeXY();
						ASSERT_THAT(IsTrue(ViewportSize == FIntPoint(1280, 800) || ViewportSize == FIntPoint(1920, 1080)));
						Controller = Local;
						OriginalControlRotation = Local->GetControlRotation();
						NorthYaw = Hud->GetZoneData()->GetNorthYaw();
						HudWidget->SetTargetCardText(
							FText::FromString(TEXT("HUD capture target")), FText::FromString(TEXT("Resolved target details.")));
						ASSERT_THAT(IsTrue(TargetGlow->GetVisibility() == ESlateVisibility::HitTestInvisible));
					});
			CaptureExtremeBearing(60.f, TEXT("LeftExtreme"));
			CaptureExtremeBearing(-60.f, TEXT("RightExtreme"));
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
