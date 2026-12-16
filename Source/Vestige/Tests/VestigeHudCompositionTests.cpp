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
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeZoneData.h"
#include "Engine/Texture2D.h"
#include "Engine/UserInterfaceSettings.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeHotbarWidget.h"
#include "UI/VestigeHudWidget.h"

namespace VestigeHudCompositionTests
{
	bool UsesTexture(const UImage* Image, const UTexture2D* ExpectedTexture)
	{
		return Image && ExpectedTexture && Image->GetBrush().GetResourceObject() == ExpectedTexture;
	}

	bool UsesHudTexture(const UImage* Image, const TCHAR* TextureName)
	{
		if (!Image)
		{
			return false;
		}

		const FString TexturePath = FString::Printf(TEXT("/Game/Vestige/UI/HUD/%s.%s"), TextureName, TextureName);
		const UTexture2D* ExpectedTexture = LoadObject<UTexture2D>(nullptr, *TexturePath);
		return UsesTexture(Image, ExpectedTexture);
	}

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

	bool HasFrameLampSlot(const UWidget* Lamp, const UWidget* Card, bool bRightEdge)
	{
		const UCanvasPanelSlot* Slot = Lamp ? Cast<UCanvasPanelSlot>(Lamp->Slot) : nullptr;
		if (!Slot || Lamp->GetParent() != Card)
		{
			return false;
		}

		const float Edge = bRightEdge ? 1.f : 0.f;
		const float Position = bRightEdge ? -12.f : 12.f;
		const FVector2D ExpectedAnchor(Edge, 0.5f);
		const FVector2D ExpectedAlignment(Edge, 0.f);
		const FAnchors Anchors = Slot->GetAnchors();
		const FMargin Offsets = Slot->GetOffsets();
		return Anchors.Minimum.Equals(ExpectedAnchor, 0.01f) && Anchors.Maximum.Equals(ExpectedAnchor, 0.01f)
			&& Slot->GetAlignment().Equals(ExpectedAlignment, 0.01f) && FMath::IsNearlyEqual(Offsets.Left, Position, 0.01f)
			&& FMath::IsNearlyEqual(Offsets.Top, -46.f, 0.01f) && FMath::IsNearlyEqual(Offsets.Right, 36.f, 0.01f)
			&& FMath::IsNearlyEqual(Offsets.Bottom, 92.f, 0.01f);
	}

	bool HasBezelBelowGlow(const UWidget* Bezel, const UWidget* Glow)
	{
		const UCanvasPanelSlot* BezelSlot = Bezel ? Cast<UCanvasPanelSlot>(Bezel->Slot) : nullptr;
		const UCanvasPanelSlot* GlowSlot = Glow ? Cast<UCanvasPanelSlot>(Glow->Slot) : nullptr;
		return BezelSlot && GlowSlot && BezelSlot->GetZOrder() == 0 && GlowSlot->GetZOrder() == 1;
	}

	bool HasZOrder(const UWidget* Widget, int32 ExpectedZOrder)
	{
		const UCanvasPanelSlot* Slot = Widget ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr;
		return Slot && Slot->GetZOrder() == ExpectedZOrder;
	}

	bool HasMinimumEdgeInset(const UWidget* TextPanel, bool bRightEdge)
	{
		const UCanvasPanelSlot* Slot = TextPanel ? Cast<UCanvasPanelSlot>(TextPanel->Slot) : nullptr;
		if (!Slot)
		{
			return false;
		}
		const FMargin Offsets = Slot->GetOffsets();
		return bRightEdge ? Offsets.Right >= 56.f : Offsets.Left >= 56.f;
	}

	bool MatchesVignetteLayout(const UImage* Vignette, const FVestigeHudCardLayout& Layout)
	{
		const UCanvasPanelSlot* Slot = Vignette ? Cast<UCanvasPanelSlot>(Vignette->Slot) : nullptr;
		if (!Slot)
		{
			return false;
		}

		const double ExpectedWidth = Layout.CardSize.X * 0.35;
		const double ExpectedHeight = ExpectedWidth * 2.0 / 3.0;
		const double ExpectedRightInset = Layout.Margin * 0.5;
		const double ExpectedBottomInset = Layout.Margin * 0.375;
		const FVector2D ExpectedAnchor(1.f, 1.f);
		const FMargin Offsets = Slot->GetOffsets();
		return Slot->GetAnchors().Minimum.Equals(ExpectedAnchor, 0.01f) && Slot->GetAnchors().Maximum.Equals(ExpectedAnchor, 0.01f)
			&& Slot->GetAlignment().Equals(ExpectedAnchor, 0.01f) && !Slot->GetAutoSize()
			&& FMath::IsNearlyEqual(static_cast<double>(Offsets.Left), -ExpectedRightInset, 0.01)
			&& FMath::IsNearlyEqual(static_cast<double>(Offsets.Top), -ExpectedBottomInset, 0.01)
			&& FMath::IsNearlyEqual(static_cast<double>(Offsets.Right), ExpectedWidth, 0.01)
			&& FMath::IsNearlyEqual(static_cast<double>(Offsets.Bottom), ExpectedHeight, 0.01);
	}

	TEST_CLASS(HudComposition, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeHudWidget* Hud = nullptr;
		TSharedPtr<SWidget> SlateWidget;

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
			const UImage* StatusFrame = Cast<UImage>(Hud->GetWidgetFromName(TEXT("StatusFrame")));
			const UImage* TargetFrame = Cast<UImage>(Hud->GetWidgetFromName(TEXT("TargetFrame")));
			const UImage* ZoneVignette = Cast<UImage>(Hud->GetWidgetFromName(TEXT("ZoneVignette")));
			const UImage* HeadingMarker = Cast<UImage>(Compass->GetWidgetFromName(TEXT("HeadingMarker")));
			const UImage* CompassLeftLamp = Cast<UImage>(Compass->GetWidgetFromName(TEXT("LeftFrameLampGlow")));
			const UImage* CompassRightLamp = Cast<UImage>(Compass->GetWidgetFromName(TEXT("RightFrameLampGlow")));
			const UImage* StaminaLens = Cast<UImage>(Hud->GetWidgetFromName(TEXT("StaminaLens")));
			const UImage* StaminaLight = Cast<UImage>(Hud->GetWidgetFromName(TEXT("StaminaLight")));
			const UImage* TargetBezel = Cast<UImage>(Hud->GetWidgetFromName(TEXT("TargetFrameLampBezel")));
			const UImage* TargetGlow = Cast<UImage>(Hud->GetWidgetFromName(TEXT("TargetFrameLampGlow")));
			const UVestigeHotbarWidget* Hotbar = Cast<UVestigeHotbarWidget>(Hud->GetWidgetFromName(TEXT("Hotbar")));
			ASSERT_THAT(IsNotNull(Root));
			ASSERT_THAT(IsNotNull(Status));
			ASSERT_THAT(IsNotNull(Target));
			ASSERT_THAT(IsNotNull(CompassRoot));
			ASSERT_THAT(IsNotNull(CompassViewport));
			ASSERT_THAT(IsNotNull(CompassFrame));
			ASSERT_THAT(IsNotNull(StatusFrame));
			ASSERT_THAT(IsNotNull(TargetFrame));
			ASSERT_THAT(IsNotNull(ZoneVignette));
			ASSERT_THAT(IsNotNull(HeadingMarker));
			ASSERT_THAT(IsTrue(CompassLeftLamp && CompassRightLamp));
			ASSERT_THAT(IsTrue(StaminaLens && StaminaLight && Hotbar));
			ASSERT_THAT(IsTrue(TargetBezel && TargetGlow));
			ASSERT_THAT(IsTrue(IsInside(Status, Root)));
			ASSERT_THAT(IsTrue(IsInside(Target, Root)));
			ASSERT_THAT(IsTrue(IsInside(Compass, Root)));
			ASSERT_THAT(IsTrue(IsInside(CompassViewport, CompassRoot)));
			ASSERT_THAT(IsTrue(IsInside(CompassFrame, CompassRoot)));
			ASSERT_THAT(IsTrue(HasZOrder(StatusFrame, -1)));
			ASSERT_THAT(IsTrue(HasZOrder(TargetFrame, -1)));
			ASSERT_THAT(IsTrue(HasZOrder(CompassFrame, -1)));
			ASSERT_THAT(IsTrue(IsInside(CompassLeftLamp, CompassRoot)));
			ASSERT_THAT(IsTrue(IsInside(CompassRightLamp, CompassRoot)));
			ASSERT_THAT(IsTrue(CompassViewport->GetClipping() == EWidgetClipping::ClipToBounds));
			ASSERT_THAT(IsTrue(IsInside(StatusFrame, Status)));
			ASSERT_THAT(IsTrue(IsInside(TargetFrame, Target)));
			ASSERT_THAT(IsTrue(IsInside(ZoneVignette, Status)));
			ASSERT_THAT(IsTrue(UsesHudTexture(StatusFrame, TEXT("T_HUD_StatusFrame"))));
			ASSERT_THAT(IsTrue(UsesHudTexture(TargetFrame, TEXT("T_HUD_StatusFrame"))));
			ASSERT_THAT(IsTrue(UsesHudTexture(CompassFrame, TEXT("T_HUD_CompassFrame"))));
			ASSERT_THAT(IsTrue(UsesHudTexture(ZoneVignette, TEXT("T_HUD_FarmVignette"))));
			ASSERT_THAT(IsTrue(UsesHudTexture(HeadingMarker, TEXT("T_HUD_Heading"))));
			ASSERT_THAT(IsTrue(IsInside(StaminaLens, Status)));
			ASSERT_THAT(IsTrue(IsInside(StaminaLight, Status)));
			ASSERT_THAT(IsTrue(TargetBezel->GetParent() == Target));
			ASSERT_THAT(IsTrue(TargetGlow->GetParent() == Target));
			ASSERT_THAT(IsTrue(TargetBezel->GetVisibility() != ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(TargetGlow->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(StaminaLens->GetParent() == Status));
			ASSERT_THAT(IsTrue(StaminaLight->GetParent() == Status));
			ASSERT_THAT(IsTrue(StaminaLens->GetVisibility() != ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(UsesHudTexture(StaminaLens, TEXT("T_HUD_FrameLampBezel"))));
			ASSERT_THAT(IsTrue(UsesHudTexture(StaminaLight, TEXT("T_HUD_FrameLampGlow"))));
			ASSERT_THAT(IsTrue(UsesHudTexture(TargetBezel, TEXT("T_HUD_FrameLampBezel"))));
			ASSERT_THAT(IsTrue(UsesHudTexture(TargetGlow, TEXT("T_HUD_FrameLampGlow"))));
			ASSERT_THAT(IsTrue(HasBezelBelowGlow(StaminaLens, StaminaLight)));
			ASSERT_THAT(IsTrue(HasBezelBelowGlow(TargetBezel, TargetGlow)));
			ASSERT_THAT(IsTrue(HasFrameLampSlot(StaminaLens, Status, false)));
			ASSERT_THAT(IsTrue(HasFrameLampSlot(StaminaLight, Status, false)));
			ASSERT_THAT(IsTrue(HasFrameLampSlot(TargetBezel, Target, true)));
			ASSERT_THAT(IsTrue(HasFrameLampSlot(TargetGlow, Target, true)));
			const UWidget* StatusLines = Hud->GetWidgetFromName(TEXT("HudStatusLines"));
			const UWidget* TargetLines = Hud->GetWidgetFromName(TEXT("TargetLines"));
			ASSERT_THAT(IsNotNull(StatusLines));
			ASSERT_THAT(IsNotNull(TargetLines));
			const UCanvasPanelSlot* StatusLinesSlot = Cast<UCanvasPanelSlot>(StatusLines->Slot);
			const UCanvasPanelSlot* TargetLinesSlot = Cast<UCanvasPanelSlot>(TargetLines->Slot);
			ASSERT_THAT(IsTrue(StatusLinesSlot && TargetLinesSlot));
			ASSERT_THAT(IsTrue(StatusLines->GetParent() == Status));
			ASSERT_THAT(IsTrue(TargetLines->GetParent() == Target));
			constexpr float ExpectedCardTextTopInset = 36.f;
			ASSERT_THAT(IsNear(StatusLinesSlot->GetOffsets().Top, ExpectedCardTextTopInset, 0.01f));
			ASSERT_THAT(IsNear(TargetLinesSlot->GetOffsets().Top, ExpectedCardTextTopInset, 0.01f));
			ASSERT_THAT(IsTrue(HasMinimumEdgeInset(StatusLines, false)));
			ASSERT_THAT(IsTrue(HasMinimumEdgeInset(TargetLines, true)));
			const UCanvasPanel* HotbarRoot = Hotbar->WidgetTree ? Cast<UCanvasPanel>(Hotbar->WidgetTree->RootWidget) : nullptr;
			ASSERT_THAT(IsNotNull(HotbarRoot));
			ASSERT_THAT(IsTrue(HotbarRoot->GetFName() == FName(TEXT("HotbarLampRoot"))));
			ASSERT_THAT(AreEqual(HotbarRoot->GetChildrenCount(), 5));
			const UWidget* OriginalHotbarContent = HotbarRoot->GetChildAt(0);
			const UWidget* ItemInHandText = Hotbar->GetWidgetFromName(TEXT("ItemInHandText"));
			ASSERT_THAT(IsNotNull(OriginalHotbarContent));
			ASSERT_THAT(IsNotNull(ItemInHandText));
			ASSERT_THAT(IsTrue(OriginalHotbarContent->GetParent() == HotbarRoot));
			ASSERT_THAT(IsTrue(IsInside(ItemInHandText, OriginalHotbarContent)));
			const UImage* HotbarLeftLamp = Cast<UImage>(Hotbar->GetWidgetFromName(TEXT("LeftFrameLampGlow")));
			const UImage* HotbarRightLamp = Cast<UImage>(Hotbar->GetWidgetFromName(TEXT("RightFrameLampGlow")));
			ASSERT_THAT(IsTrue(HotbarLeftLamp && HotbarRightLamp));
			ASSERT_THAT(IsTrue(IsInside(HotbarLeftLamp, HotbarRoot)));
			ASSERT_THAT(IsTrue(IsInside(HotbarRightLamp, HotbarRoot)));
			for (const FName Side : {FName(TEXT("LeftFrameLamp")), FName(TEXT("RightFrameLamp"))})
			{
				const FString BezelName = Side.ToString() + TEXT("Bezel");
				const FString GlowName = Side.ToString() + TEXT("Glow");
				const UImage* CompassBezel = Cast<UImage>(Compass->GetWidgetFromName(*BezelName));
				const UImage* CompassGlow = Cast<UImage>(Compass->GetWidgetFromName(*GlowName));
				const UImage* HotbarBezel = Cast<UImage>(Hotbar->GetWidgetFromName(*BezelName));
				const UImage* HotbarGlow = Cast<UImage>(Hotbar->GetWidgetFromName(*GlowName));
				ASSERT_THAT(IsTrue(CompassBezel && CompassGlow && HotbarBezel && HotbarGlow));
				ASSERT_THAT(IsTrue(HasZOrder(CompassBezel, 1)));
				ASSERT_THAT(IsTrue(HasZOrder(CompassGlow, 2)));
				ASSERT_THAT(IsTrue(HasBezelBelowGlow(HotbarBezel, HotbarGlow)));
				ASSERT_THAT(IsTrue(UsesHudTexture(CompassBezel, TEXT("T_HUD_FrameLampBezel"))));
				ASSERT_THAT(IsTrue(UsesHudTexture(CompassGlow, TEXT("T_HUD_FrameLampGlow"))));
				ASSERT_THAT(IsTrue(UsesHudTexture(HotbarBezel, TEXT("T_HUD_FrameLampBezel"))));
				ASSERT_THAT(IsTrue(UsesHudTexture(HotbarGlow, TEXT("T_HUD_FrameLampGlow"))));
				ASSERT_THAT(IsTrue(IsInside(HotbarBezel, HotbarRoot)));
				ASSERT_THAT(IsTrue(IsInside(HotbarGlow, HotbarRoot)));
			}
		}

		TEST_METHOD(CompassPanoramasUseTheSelectedZoneTexture)
		{
			Spawner.InitializeGameSubsystems();
			SlateWidget = Hud->TakeWidget();
			ASSERT_THAT(IsTrue(SlateWidget.IsValid()));

			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			TArray<const UVestigeContentData*> Definitions;
			Catalog->FindAll(UVestigeZoneData::AssetType, Definitions);
			ASSERT_THAT(IsFalse(Definitions.IsEmpty()));
			const UVestigeZoneData* Zone = Cast<UVestigeZoneData>(Definitions[0]);
			ASSERT_THAT(IsNotNull(Zone));

			UVestigeCompassWidget* Compass = Cast<UVestigeCompassWidget>(Hud->GetWidgetFromName(TEXT("Compass")));
			UImage* PanoramaA = Compass ? Cast<UImage>(Compass->GetWidgetFromName(TEXT("PanoramaA"))) : nullptr;
			UImage* PanoramaB = Compass ? Cast<UImage>(Compass->GetWidgetFromName(TEXT("PanoramaB"))) : nullptr;
			ASSERT_THAT(IsTrue(Compass && PanoramaA && PanoramaB));
			Compass->SetZone(Zone);
			Compass->SetView(Zone->GetNorthYaw(), 960.f, 1920.f, 960.f);
			Compass->SetAvailable(true);

			TestCommandBuilder
				.Until(
					TEXT("the compass loads its panorama"),
					[this, Compass]()
					{
						return Compass->GetVisibility() == ESlateVisibility::HitTestInvisible;
					},
					FTimespan::FromSeconds(15.0))
				.Then(
					[this, Zone, PanoramaA, PanoramaB]()
					{
						const UTexture2D* ExpectedPanorama = Zone->GetPanorama().Get();
						ASSERT_THAT(IsNotNull(ExpectedPanorama));
						ASSERT_THAT(IsTrue(UsesTexture(PanoramaA, ExpectedPanorama)));
						ASSERT_THAT(IsTrue(UsesTexture(PanoramaB, ExpectedPanorama)));
					});
		}

		TEST_METHOD(TargetLampFollowsTargetAndIdleSetters)
		{
			UImage* TargetGlow = Cast<UImage>(Hud->GetWidgetFromName(TEXT("TargetFrameLampGlow")));
			ASSERT_THAT(IsNotNull(TargetGlow));

			Hud->SetTargetCardText(FText::FromString(TEXT("Farm target")), FText::FromString(TEXT("Target details unavailable.")));
			ASSERT_THAT(IsTrue(TargetGlow->GetVisibility() == ESlateVisibility::HitTestInvisible));

			Hud->SetIdleCardText(FText::FromString(TEXT("A field note")));
			ASSERT_THAT(IsTrue(TargetGlow->GetVisibility() == ESlateVisibility::Collapsed));

			Hud->SetTargetCardText(FText::FromString(TEXT("Another target")), FText::GetEmpty());
			ASSERT_THAT(IsTrue(TargetGlow->GetVisibility() == ESlateVisibility::HitTestInvisible));
			Hud->SetIdleCardText(FText::GetEmpty());
			ASSERT_THAT(IsTrue(TargetGlow->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(LongTargetNameWrapsWithinTheClearanceAtMinimumCardWidth)
		{
			const TSharedPtr<SWidget> Slate = Hud->TakeWidget();
			ASSERT_THAT(IsTrue(Slate.IsValid()));
			Hud->UpdateCardLayoutForTests(FVector2D(1280, 800), 100);

			const FVestigeHudCardLayout Layout = UVestigeHudWidget::CalculateCardLayout(FVector2D(1280, 800), 100);
			const UWidget* Target = Hud->GetWidgetFromName(TEXT("TargetCard"));
			const UCanvasPanelSlot* TargetCardSlot = Target ? Cast<UCanvasPanelSlot>(Target->Slot) : nullptr;
			const UWidget* TargetLines = Hud->GetWidgetFromName(TEXT("TargetLines"));
			const UCanvasPanelSlot* TargetLinesSlot = TargetLines ? Cast<UCanvasPanelSlot>(TargetLines->Slot) : nullptr;
			UTextBlock* TargetName = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("TargetNameText")));
			ASSERT_THAT(IsTrue(TargetCardSlot && TargetLinesSlot && TargetName));
			ASSERT_THAT(IsNear(Layout.CardSize.X, 432.0, 0.1));
			ASSERT_THAT(IsNear(static_cast<double>(TargetCardSlot->GetOffsets().Right), Layout.CardSize.X, 0.1));

			const FString LongName = TEXT("An unusually long target name that must wrap before reaching the right-hand lamp");
			Hud->SetTargetCardText(FText::FromString(LongName), FText::FromString(TEXT("Long details remain inside the target card.")));
			ASSERT_THAT(IsTrue(TargetName->GetText().ToString() == LongName));
			ASSERT_THAT(IsTrue(TargetName->GetAutoWrapText()));

			const FAnchors Anchors = TargetLinesSlot->GetAnchors();
			const FMargin Offsets = TargetLinesSlot->GetOffsets();
			const float TextMinimumX = Anchors.Minimum.X * Layout.CardSize.X + Offsets.Left;
			const float TextMaximumX = Anchors.Maximum.X * Layout.CardSize.X - Offsets.Right;
			constexpr float LampLeftEdgeInset = 48.f;
			constexpr float TextLampGap = 8.f;
			const float LampLeft = Layout.CardSize.X - LampLeftEdgeInset;
			ASSERT_THAT(IsTrue(TextMaximumX > TextMinimumX));
			ASSERT_THAT(IsTrue(TextMaximumX + TextLampGap <= LampLeft));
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

		TEST_METHOD(RuntimeFramesScaleBelowTheReferenceSize)
		{
			// Construct the HUD so its runtime canvas slots are available.
			const TSharedPtr<SWidget> Slate = Hud->TakeWidget();
			ASSERT_THAT(IsTrue(Slate.IsValid()));
			const UWidget* Status = Hud->GetWidgetFromName(TEXT("StatusCard"));
			const UWidget* Target = Hud->GetWidgetFromName(TEXT("TargetCard"));
			const UWidget* Compass = Hud->GetWidgetFromName(TEXT("Compass"));
			const UCanvasPanelSlot* StatusSlot = Status ? Cast<UCanvasPanelSlot>(Status->Slot) : nullptr;
			const UCanvasPanelSlot* TargetSlot = Target ? Cast<UCanvasPanelSlot>(Target->Slot) : nullptr;
			const UCanvasPanelSlot* CompassSlot = Compass ? Cast<UCanvasPanelSlot>(Compass->Slot) : nullptr;
			ASSERT_THAT(IsTrue(StatusSlot && TargetSlot && CompassSlot));

			Hud->UpdateCardLayoutForTests(FVector2D(1920, 1080), 100);
			const FMargin NormalStatus = StatusSlot->GetOffsets();
			const FMargin NormalTarget = TargetSlot->GetOffsets();
			const FMargin NormalCompass = CompassSlot->GetOffsets();
			ASSERT_THAT(IsTrue(Hud->GetCompassFrameWidthForTests() < 1920.f * 0.5f));

			Hud->UpdateCardLayoutForTests(FVector2D(3200, 1800), 60);
			const FMargin SmallStatus = StatusSlot->GetOffsets();
			const FMargin SmallTarget = TargetSlot->GetOffsets();
			const FMargin SmallCompass = CompassSlot->GetOffsets();
			ASSERT_THAT(IsNear(SmallStatus.Right * 0.6f, NormalStatus.Right * 0.6f, 0.1f));
			ASSERT_THAT(IsNear(SmallStatus.Bottom * 0.6f, NormalStatus.Bottom * 0.6f, 0.1f));
			ASSERT_THAT(IsNear(SmallStatus.Left * 0.6f, NormalStatus.Left * 0.6f, 0.1f));
			ASSERT_THAT(IsNear(SmallTarget.Right, SmallStatus.Right, 0.1f));
			ASSERT_THAT(IsNear(SmallTarget.Bottom, SmallStatus.Bottom, 0.1f));
			ASSERT_THAT(IsNear(SmallCompass.Right, NormalCompass.Right, 0.1f));
			ASSERT_THAT(IsNear(Hud->GetCompassFrameWidthForTests(), SmallCompass.Right, 0.1f));
			ASSERT_THAT(IsNear(CompassSlot->GetAnchors().Minimum.X, 0.5, 0.1));

			Hud->UpdateCardLayoutForTests(FVector2D(1280, 720), 150);
			ASSERT_THAT(IsNear(CompassSlot->GetOffsets().Right, NormalCompass.Right * (1280.f / 1920.f), 0.1f));
			ASSERT_THAT(IsNear(Hud->GetCompassFrameWidthForTests(), CompassSlot->GetOffsets().Right, 0.1f));
			ASSERT_THAT(IsTrue(StatusSlot->GetOffsets().Top < -150.f));
		}

		TEST_METHOD(ZoneVignetteTracksCardWidthAndMargin)
		{
			const TSharedPtr<SWidget> Slate = Hud->TakeWidget();
			ASSERT_THAT(IsTrue(Slate.IsValid()));
			const UImage* Vignette = Cast<UImage>(Hud->GetWidgetFromName(TEXT("ZoneVignette")));
			ASSERT_THAT(IsNotNull(Vignette));

			Hud->UpdateCardLayoutForTests(FVector2D(1280, 800), 100);
			const FVestigeHudCardLayout ReferenceLayout = UVestigeHudWidget::CalculateCardLayout(FVector2D(1280, 800), 100);
			ASSERT_THAT(IsTrue(MatchesVignetteLayout(Vignette, ReferenceLayout)));

			Hud->UpdateCardLayoutForTests(FVector2D(1920, 1080), 100);
			const FVestigeHudCardLayout FullScaleLayout = UVestigeHudWidget::CalculateCardLayout(FVector2D(1920, 1080), 100);
			ASSERT_THAT(IsTrue(MatchesVignetteLayout(Vignette, FullScaleLayout)));

			Hud->UpdateCardLayoutForTests(FVector2D(1920, 1080), 60);
			const FVestigeHudCardLayout ReducedScaleLayout = UVestigeHudWidget::CalculateCardLayout(FVector2D(1920, 1080), 60);
			ASSERT_THAT(IsTrue(MatchesVignetteLayout(Vignette, ReducedScaleLayout)));
			ASSERT_THAT(IsTrue(ReducedScaleLayout.CardSize.X < FullScaleLayout.CardSize.X));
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
			const TSharedRef<SWidget> SlateView = Hud->TakeWidget();
			static_cast<void>(SlateView);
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
