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
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif
#include "ContentStreaming.h"
#include "Tests/VestigeTestGame.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeTargetCardView.h"
#include "UnrealClient.h"

namespace VestigeCompassTests
{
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

		static constexpr float FrameWidth = 816.f;
		static constexpr float ViewportWidth = 1920.f;
		static constexpr float PlayerX = 960.f;
		static constexpr float HeadingStep = 5.f;
		/** A label counts as readable above this opacity. */
		static constexpr float ReadableOpacity = 0.5f;

		UTextBlock* GetLabel(int32 Index) const
		{
			static const TCHAR* const Names[] = {TEXT("DirectionN"), TEXT("DirectionNE"), TEXT("DirectionE"), TEXT("DirectionSE"),
				TEXT("DirectionS"), TEXT("DirectionSW"), TEXT("DirectionW"), TEXT("DirectionNW")};
			return Cast<UTextBlock>(CompassWidget->GetWidgetFromName(Names[Index]));
		}

		static const UCanvasPanelSlot* GetCanvasSlot(const UWidget* Widget)
		{
			return Widget ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr;
		}

		/** True when every part the layout checks is in the Blueprint. */
		bool HasParts() const
		{
			for (int32 Index = 0; Index < 8; ++Index)
			{
				if (!GetCanvasSlot(GetLabel(Index)))
				{
					return false;
				}
			}
			const UWidget* Viewport = CompassWidget->GetWidgetFromName(TEXT("CompassViewport"));
			const UWidget* Marker = CompassWidget->GetWidgetFromName(TEXT("HeadingMarker"));
			const UCanvasPanelSlot* ViewportSlot = GetCanvasSlot(Viewport);
			const UCanvasPanelSlot* RailSlot = Marker ? GetCanvasSlot(Marker->GetParent()) : nullptr;
			if (!ViewportSlot || !RailSlot || !ViewportSlot->GetAnchors().IsStretchedHorizontal()
				|| !RailSlot->GetAnchors().IsStretchedHorizontal())
			{
				return false;
			}
			return GetCanvasSlot(Marker) && GetCanvasSlot(CompassWidget->GetWidgetFromName(TEXT("StripA")))
				&& GetCanvasSlot(CompassWidget->GetWidgetFromName(TEXT("StripB")));
		}

		float LabelX(int32 Index) const { return GetCanvasSlot(GetLabel(Index))->GetPosition().X; }

		float MarkerX() const { return GetCanvasSlot(CompassWidget->GetWidgetFromName(TEXT("HeadingMarker")))->GetPosition().X; }

		float WindowWidth(float Frame) const
		{
			const FMargin Inset = GetCanvasSlot(CompassWidget->GetWidgetFromName(TEXT("CompassViewport")))->GetOffsets();
			return Frame - Inset.Left - Inset.Right;
		}

		float StripLeft(const TCHAR* Name) const { return GetCanvasSlot(CompassWidget->GetWidgetFromName(Name))->GetOffsets().Left; }

		float StripWidth() const { return GetCanvasSlot(CompassWidget->GetWidgetFromName(TEXT("StripA")))->GetOffsets().Right; }

		TEST_METHOD(TheSpanShowsFourOrFiveReadableLabelsAtEveryHeading)
		{
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			ASSERT_THAT(IsTrue(HasParts()));
			const float Window = WindowWidth(FrameWidth);
			for (float Yaw = -180.f; Yaw < 180.f; Yaw += HeadingStep)
			{
				CompassWidget->SetView(Yaw, PlayerX, ViewportWidth, FrameWidth);
				int32 Readable = 0;
				for (int32 Index = 0; Index < 8; ++Index)
				{
					const float Opacity = GetLabel(Index)->GetRenderOpacity();
					Readable += Opacity > ReadableOpacity ? 1 : 0;
					if (Opacity > 0.f)
					{
						// A label that shows is never cut by the window's edge.
						const float Half = GetCanvasSlot(GetLabel(Index))->GetSize().X / 2.f;
						ASSERT_THAT(IsTrue(LabelX(Index) - Half >= 0.f && LabelX(Index) + Half <= Window));
					}
				}
				const FString Message = FString::Printf(TEXT("%d readable labels facing yaw %.0f"), Readable, Yaw);
				ASSERT_THAT(IsTrue(Readable == 4 || Readable == 5, *Message));
			}
		}

		TEST_METHOD(TheMarkerSitsOnTheLabelOfTheBearingFaced)
		{
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			ASSERT_THAT(IsTrue(HasParts()));
			for (int32 Index = 0; Index < 8; ++Index)
			{
				CompassWidget->SetView(UVestigeCompassWidget::DirectionYaw(0.f, Index), PlayerX, ViewportWidth, FrameWidth);
				ASSERT_THAT(IsNear(MarkerX(), LabelX(Index), 0.1f));
				ASSERT_THAT(IsNear(GetLabel(Index)->GetRenderOpacity(), 1.f, 0.01f));
			}
			// The marker's rail and the window are inset the same, or the two would disagree about where the player is.
			const UWidget* Marker = CompassWidget->GetWidgetFromName(TEXT("HeadingMarker"));
			const UCanvasPanelSlot* RailSlot = GetCanvasSlot(Marker->GetParent());
			const UCanvasPanelSlot* ViewportSlot = GetCanvasSlot(CompassWidget->GetWidgetFromName(TEXT("CompassViewport")));
			ASSERT_THAT(IsTrue(RailSlot && ViewportSlot));
			ASSERT_THAT(IsNear(RailSlot->GetOffsets().Left, ViewportSlot->GetOffsets().Left, 0.01f));
			ASSERT_THAT(IsNear(RailSlot->GetOffsets().Right, ViewportSlot->GetOffsets().Right, 0.01f));
		}

		TEST_METHOD(TurningMovesEveryLabelAndTheStripsByTheSameDistance)
		{
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			ASSERT_THAT(IsTrue(HasParts()));
			CompassWidget->SetView(20.f, PlayerX, ViewportWidth, FrameWidth);
			float Before[8] = {};
			for (int32 Index = 0; Index < 8; ++Index)
			{
				Before[Index] = LabelX(Index);
			}
			const float StripBefore = StripLeft(TEXT("StripA"));
			CompassWidget->SetView(30.f, PlayerX, ViewportWidth, FrameWidth);
			const float Moved = LabelX(0) - Before[0];
			ASSERT_THAT(IsTrue(Moved < 0.f));
			for (int32 Index = 1; Index < 8; ++Index)
			{
				ASSERT_THAT(IsNear(LabelX(Index) - Before[Index], Moved, 0.01f));
			}
			// The strips may have wrapped by a whole circle; the remainder is the labels' distance.
			const float Width = StripWidth();
			float Remainder = FMath::Fmod(StripLeft(TEXT("StripA")) - StripBefore - Moved, Width);
			Remainder = Remainder < 0.f ? Remainder + Width : Remainder;
			ASSERT_THAT(IsTrue(Remainder < 0.01f || Width - Remainder < 0.01f));
		}

		/** Player positions in the viewport: the centre, near each end of the window and outside it. */
		static constexpr float PlayerPositions[] = {PlayerX, 400.f, 1500.f, 20.f, 1900.f};

		TEST_METHOD(AnOffCentrePlayerMovesOnlyTheMarker)
		{
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			ASSERT_THAT(IsTrue(HasParts()));
			const float Left = GetCanvasSlot(CompassWidget->GetWidgetFromName(TEXT("CompassViewport")))->GetOffsets().Left;
			for (const float Yaw : {-170.f, -45.f, 0.f, 80.f, 135.f})
			{
				CompassWidget->SetView(Yaw, PlayerX, ViewportWidth, FrameWidth);
				float LabelsAtCentre[8] = {};
				float OpacityAtCentre[8] = {};
				for (int32 Index = 0; Index < 8; ++Index)
				{
					LabelsAtCentre[Index] = LabelX(Index);
					OpacityAtCentre[Index] = GetLabel(Index)->GetRenderOpacity();
				}
				const float StripAtCentre = StripLeft(TEXT("StripA"));
				const float StripBAtCentre = StripLeft(TEXT("StripB"));
				for (const float Position : PlayerPositions)
				{
					CompassWidget->SetView(Yaw, Position, ViewportWidth, FrameWidth);
					const FString Message = FString::Printf(TEXT("yaw %.0f, player at %.0f"), Yaw, Position);
					ASSERT_THAT(IsNear(MarkerX() + Left, Position - (ViewportWidth - FrameWidth) / 2.f, 0.1f, *Message));
					ASSERT_THAT(IsNear(StripLeft(TEXT("StripA")), StripAtCentre, 0.01f, *Message));
					ASSERT_THAT(IsNear(StripLeft(TEXT("StripB")), StripBAtCentre, 0.01f, *Message));
					for (int32 Index = 0; Index < 8; ++Index)
					{
						ASSERT_THAT(IsNear(LabelX(Index), LabelsAtCentre[Index], 0.01f, *Message));
						ASSERT_THAT(IsNear(GetLabel(Index)->GetRenderOpacity(), OpacityAtCentre[Index], 0.01f, *Message));
					}
				}
			}
		}

		TEST_METHOD(NoLabelBehindThePlayerShows)
		{
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			ASSERT_THAT(IsTrue(HasParts()));
			// The window shows 225 degrees; anything further than half of that from the view is behind the player.
			constexpr float HalfVisibleDegrees = 112.5f;
			for (const float Position : PlayerPositions)
			{
				for (float Yaw = -180.f; Yaw < 180.f; Yaw += HeadingStep)
				{
					CompassWidget->SetView(Yaw, Position, ViewportWidth, FrameWidth);
					for (int32 Index = 0; Index < 8; ++Index)
					{
						const float Relative = UVestigeCompassWidget::RelativeBearing(UVestigeCompassWidget::DirectionYaw(0.f, Index), Yaw);
						if (FMath::Abs(Relative) > HalfVisibleDegrees)
						{
							const FString Message = FString::Printf(TEXT("label %d shows behind the player at yaw %.0f, player at %.0f"), Index, Yaw, Position);
							ASSERT_THAT(IsNear(GetLabel(Index)->GetRenderOpacity(), 0.f, 0.001f, *Message));
						}
					}
				}
			}
		}

		TEST_METHOD(APointAnchoredWindowHidesTheCompass)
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
			ASSERT_THAT(IsTrue(HasParts()));
			CompassWidget->SetZone(Zone);
			CompassWidget->SetView(Zone->GetNorthYaw(), PlayerX, ViewportWidth, FrameWidth);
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
					[this]()
					{
						TestRunner->AddExpectedMessagePlain(TEXT("isn't a stretched canvas slot"), ELogVerbosity::Warning);
						UCanvasPanelSlot* ViewportSlot = Cast<UCanvasPanelSlot>(CompassWidget->GetWidgetFromName(TEXT("CompassViewport"))->Slot);
						ASSERT_THAT(IsNotNull(ViewportSlot));
						ViewportSlot->SetAnchors(FAnchors(0.5f, 0.f));
						CompassWidget->SetView(10.f, PlayerX, ViewportWidth, FrameWidth);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::Collapsed));
						// The warning is written once, not on every view change.
						CompassWidget->SetView(20.f, PlayerX, ViewportWidth, FrameWidth);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::Collapsed));
					});
		}

		TEST_METHOD(TheTwoStripsAlwaysCoverTheWholeWindow)
		{
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			ASSERT_THAT(IsTrue(HasParts()));
			const float Window = WindowWidth(FrameWidth);
			// Each strip holds the ticks and the panorama of the full circle.
			const TCHAR* const Parts[][2] = {{TEXT("TicksA"), TEXT("StripA")}, {TEXT("PanoramaA"), TEXT("StripA")},
				{TEXT("TicksB"), TEXT("StripB")}, {TEXT("PanoramaB"), TEXT("StripB")}};
			for (const TCHAR* const* Part : Parts)
			{
				const UImage* Image = Cast<UImage>(CompassWidget->GetWidgetFromName(Part[0]));
				ASSERT_THAT(IsNotNull(Image));
				ASSERT_THAT(IsTrue(Image->GetParent() == CompassWidget->GetWidgetFromName(Part[1])));
			}
			for (float Yaw = -180.f; Yaw < 180.f; Yaw += HeadingStep)
			{
				CompassWidget->SetView(Yaw, PlayerX, ViewportWidth, FrameWidth);
				const float Width = StripWidth();
				const FString Message = FString::Printf(TEXT("facing yaw %.0f"), Yaw);
				ASSERT_THAT(IsTrue(StripLeft(TEXT("StripA")) <= 0.01f, *Message));
				ASSERT_THAT(IsNear(StripLeft(TEXT("StripB")), StripLeft(TEXT("StripA")) + Width, 0.01f));
				ASSERT_THAT(IsTrue(StripLeft(TEXT("StripB")) + Width >= Window - 0.01f, *Message));
			}
		}

		TEST_METHOD(ChangingFrameWidthKeepsTheMarkerOnTheFacedLabel)
		{
			MakeCompass();
			ASSERT_THAT(IsNotNull(CompassWidget));
			ASSERT_THAT(IsTrue(HasParts()));
			const float Left = GetCanvasSlot(CompassWidget->GetWidgetFromName(TEXT("CompassViewport")))->GetOffsets().Left;
			for (const float Frame : {FrameWidth, 600.f})
			{
				// A centred player: the marker is on the faced label.
				CompassWidget->SetView(0.f, 1600.f, 3200.f, Frame);
				ASSERT_THAT(IsNear(MarkerX(), LabelX(0), 0.1f));
				// An off-centre player: the marker still projects onto the player.
				CompassWidget->SetView(0.f, 1640.f, 3200.f, Frame);
				ASSERT_THAT(IsNear(MarkerX() + Left, 1640.f - (3200.f - Frame) / 2.f, 0.1f));
			}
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
			ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::Collapsed));
			CompassWidget->SetZone(Zone);
			CompassWidget->SetView(Zone->GetNorthYaw(), 960.f, 1920.f, FrameWidth);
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
					[this]()
					{
						CompassWidget->SetAvailable(false);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::Collapsed));
						CompassWidget->SetAvailable(true);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::HitTestInvisible));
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
						CompassWidget->SetView(0.f, 960.f, 1920.f, FrameWidth);
						ASSERT_THAT(IsTrue(CompassWidget->GetVisibility() == ESlateVisibility::HitTestInvisible));
					});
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
		double SettledSince = 0.0;

		/** True while the renderer still compiles shaders or streams textures in. */
		static bool IsLoadingContent()
		{
#if WITH_EDITOR
			if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling())
			{
				return true;
			}
#endif
			return IStreamingManager::Get().GetTextureStreamingManager().GetNumWantingResources() > 0;
		}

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
						UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
						ASSERT_THAT(IsTrue(Viewport && Viewport->Viewport));
						const FIntPoint ViewportSize = Viewport->Viewport->GetSizeXY();
						ASSERT_THAT(IsTrue(ViewportSize == FIntPoint(1280, 800) || ViewportSize == FIntPoint(1920, 1080)));
						Controller = Local;
						OriginalControlRotation = Local->GetControlRotation();
						NorthYaw = Hud->GetZoneData()->GetNorthYaw();
						HudWidget->SetTargetCard(FVestigeTargetCardView{
							FText::FromString(TEXT("HUD capture target")), FText::FromString(TEXT("Resolved target details."))});
					});
			// Textures and shaders keep loading after the HUD is up; a shot taken early shows frames and artwork missing.
			TestCommandBuilder.Until(
				TEXT("textures and shaders have finished loading"),
				[this]()
				{
					constexpr double LoadingGraceSeconds = 20.0;
					if (SettledSince == 0.0)
					{
						SettledSince = FPlatformTime::Seconds();
					}
					return FPlatformTime::Seconds() - SettledSince >= LoadingGraceSeconds && !IsLoadingContent();
				},
				FTimespan::FromSeconds(120.0));
			CaptureExtremeBearing(112.f, TEXT("LeftExtreme"));
			CaptureExtremeBearing(-112.f, TEXT("RightExtreme"));
			CaptureExtremeBearing(0.f, TEXT("North"));
			CaptureExtremeBearing(180.f, TEXT("South"));
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
