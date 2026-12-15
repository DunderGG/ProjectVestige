// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ActorTestSpawner.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "CQTest.h"
#include "Engine/UserInterfaceSettings.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeHudWidget.h"

namespace VestigeHudCompositionTests
{
	/** True when Widget belongs to Panel's hierarchy. */
	bool IsInside(const UWidget* Widget, const UWidget* Panel)
	{
		for (const UWidget* Parent = Widget ? Widget->GetParent() : nullptr; Parent; Parent = Parent->GetParent())
		{
			if (Parent == Panel)
			{
				return true;
			}
		}
		return false;
	}

	/** Evaluate a stretched canvas slot at a viewport size and its DPI scale. */
	bool MatchesCardBounds(const UWidget* Card, FVector2D Viewport, float Scale, FVector2D ExpectedMin, FVector2D ExpectedMax)
	{
		const UCanvasPanelSlot* Slot = Card ? Cast<UCanvasPanelSlot>(Card->Slot) : nullptr;
		if (!Slot)
		{
			return false;
		}
		const FAnchors Anchors = Slot->GetAnchors();
		const FMargin Offsets = Slot->GetOffsets();
		const FVector2D Min = Anchors.Minimum * Viewport + FVector2D(Offsets.Left, Offsets.Top) * Scale;
		const FVector2D Max = Anchors.Maximum * Viewport - FVector2D(Offsets.Right, Offsets.Bottom) * Scale;
		return Min.Equals(ExpectedMin, 0.1) && Max.Equals(ExpectedMax, 0.1);
	}
	TEST_CLASS(HudComposition, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeHudWidget* Hud = nullptr;

		BEFORE_EACH()
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(HudClass));
			Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Hud));
		}

		TEST_METHOD(HasSeparateCardsAndClippedCompass)
		{
			const UCanvasPanel* Root = Cast<UCanvasPanel>(Hud->GetWidgetFromName(TEXT("HudCompositionRoot")));
			const UCanvasPanel* Status = Cast<UCanvasPanel>(Hud->GetWidgetFromName(TEXT("StatusCard")));
			const UCanvasPanel* Target = Cast<UCanvasPanel>(Hud->GetWidgetFromName(TEXT("TargetCard")));
			const UVestigeCompassWidget* Compass = Cast<UVestigeCompassWidget>(Hud->GetWidgetFromName(TEXT("Compass")));
			ASSERT_THAT(IsNotNull(Compass));
			const UCanvasPanel* CompassRoot = Cast<UCanvasPanel>(Compass->GetWidgetFromName(TEXT("CompassRoot")));
			const UCanvasPanel* CompassViewport = Cast<UCanvasPanel>(Compass->GetWidgetFromName(TEXT("CompassViewport")));
			const UImage* CompassFrame = Cast<UImage>(Compass->GetWidgetFromName(TEXT("CompassFrame")));
			ASSERT_THAT(IsNotNull(Root));
			ASSERT_THAT(IsNotNull(Status));
			ASSERT_THAT(IsNotNull(Target));
			ASSERT_THAT(IsNotNull(CompassRoot));
			ASSERT_THAT(IsNotNull(CompassViewport));
			ASSERT_THAT(IsNotNull(CompassFrame));
			ASSERT_THAT(IsTrue(IsInside(Status, Root)));
			ASSERT_THAT(IsTrue(IsInside(Target, Root)));
			ASSERT_THAT(IsTrue(IsInside(Compass, Root)));
			ASSERT_THAT(IsTrue(IsInside(CompassViewport, CompassRoot)));
			ASSERT_THAT(IsTrue(IsInside(CompassFrame, CompassRoot)));
			ASSERT_THAT(IsTrue(CompassViewport->GetClipping() == EWidgetClipping::ClipToBounds));
			ASSERT_THAT(IsTrue(IsInside(Cast<UImage>(Hud->GetWidgetFromName(TEXT("StatusFrame"))), Status)));
			ASSERT_THAT(IsTrue(IsInside(Cast<UImage>(Hud->GetWidgetFromName(TEXT("TargetFrame"))), Target)));
			ASSERT_THAT(IsTrue(IsInside(Cast<UImage>(Hud->GetWidgetFromName(TEXT("ZoneVignette"))), Status)));
		}

		TEST_METHOD(AuthoredCardsKeepEqualQuarterViewportBounds)
		{
			const UWidget* Status = Hud->GetWidgetFromName(TEXT("StatusCard"));
			const UWidget* Target = Hud->GetWidgetFromName(TEXT("TargetCard"));
			const float DesktopScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(1920, 1080));
			const float SmallScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(1280, 800));
			ASSERT_THAT(IsTrue(MatchesCardBounds(Status, FVector2D(1920, 1080), DesktopScale, FVector2D(36, 774), FVector2D(516, 1044))));
			ASSERT_THAT(
				IsTrue(MatchesCardBounds(Target, FVector2D(1920, 1080), DesktopScale, FVector2D(1404, 774), FVector2D(1884, 1044))));
			// The viewport adjusts the vertical margin at runtime. The authored slots retain the baseline margin.
			const double AuthoredMargin = 36.0 * SmallScale;
			ASSERT_THAT(IsTrue(MatchesCardBounds(
				Status, FVector2D(1280, 800), SmallScale, FVector2D(24, 600 - AuthoredMargin), FVector2D(344, 800 - AuthoredMargin))));
			ASSERT_THAT(IsTrue(MatchesCardBounds(
				Target, FVector2D(1280, 800), SmallScale, FVector2D(936, 600 - AuthoredMargin), FVector2D(1256, 800 - AuthoredMargin))));
		}

		/** The frame and its hints disappear with their contents when a screen is open. */
		void CheckControlsVisibility(bool bHidden)
		{
			const UWidget* Tray = Hud->GetWidgetFromName(TEXT("HotbarTraySize"));
			const UWidget* Hints = Hud->GetWidgetFromName(TEXT("ActionHintsPanel"));
			ASSERT_THAT(IsNotNull(Tray));
			ASSERT_THAT(IsNotNull(Hints));
			const ESlateVisibility Expected = bHidden ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible;
			ASSERT_THAT(IsTrue(Tray->GetVisibility() == Expected));
			ASSERT_THAT(IsTrue(Hints->GetVisibility() == Expected));
		}

		TEST_METHOD(ControlsFollowAllScreenVisibilityHolds)
		{
			const TSharedRef<SWidget> SlateWidget = Hud->TakeWidget();
			static_cast<void>(SlateWidget);
			Hud->SetTalking(true);
			CheckControlsVisibility(true);
			Hud->SetBagOpen(true);
			Hud->SetTalking(false);
			CheckControlsVisibility(true);
			Hud->SetSettingsOpen(true);
			Hud->SetBagOpen(false);
			CheckControlsVisibility(true);
			Hud->SetSettingsOpen(false);
			CheckControlsVisibility(false);

			Hud->SetBagOpen(true);
			CheckControlsVisibility(true);
			Hud->SetBagOpen(false);
			CheckControlsVisibility(false);
			Hud->SetSettingsOpen(true);
			CheckControlsVisibility(true);
			Hud->SetSettingsOpen(false);
			CheckControlsVisibility(false);
			Hud->SetTalking(true);
			CheckControlsVisibility(true);
			Hud->SetTalking(false);
			CheckControlsVisibility(false);
		}
		TEST_METHOD(CardTextRemainsReadable)
		{
			const UWidget* Status = Hud->GetWidgetFromName(TEXT("StatusCard"));
			const UWidget* Target = Hud->GetWidgetFromName(TEXT("TargetCard"));
			ASSERT_THAT(IsNotNull(Status));
			ASSERT_THAT(IsNotNull(Target));
			const UTextBlock* StatusText = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("StatusText")));
			const UTextBlock* StaminaText = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("StaminaText")));
			const UTextBlock* TargetName = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("TargetNameText")));
			const UTextBlock* TileText = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("TileText")));
			ASSERT_THAT(IsTrue(IsInside(StatusText, Status)));
			ASSERT_THAT(IsTrue(IsInside(StaminaText, Status)));
			ASSERT_THAT(IsTrue(IsInside(TargetName, Target)));
			ASSERT_THAT(IsTrue(IsInside(TileText, Target)));
			ASSERT_THAT(IsNotNull(Hud->GetWidgetFromName(TEXT("Hotbar"))));

			// At the 1920x1080 authoring baseline, 18 units scales to 12 at 1280x800.
			constexpr float MinimumCardFontSize = 18.f;
			FString TooSmall;
			Hud->WidgetTree->ForEachWidget(
				[Status, Target, &TooSmall](UWidget* Child)
				{
					const UTextBlock* Text = Cast<UTextBlock>(Child);
					if (Text && (IsInside(Text, Status) || IsInside(Text, Target)) && Text->GetFont().Size < MinimumCardFontSize)
					{
						TooSmall += Text->GetName() + TEXT(" ");
					}
				});
			ASSERT_THAT(IsTrue(TooSmall.IsEmpty(), *TooSmall));

			const UUserWidget* Money = Cast<UUserWidget>(Hud->GetWidgetFromName(TEXT("MoneyLine")));
			ASSERT_THAT(IsTrue(IsInside(Money, Status)));
			const UTextBlock* MoneyText = Cast<UTextBlock>(Money->GetWidgetFromName(TEXT("MoneyText")));
			ASSERT_THAT(IsNotNull(MoneyText));
			ASSERT_THAT(IsTrue(MoneyText->GetFont().Size >= MinimumCardFontSize));
		}
	};
}

#endif
