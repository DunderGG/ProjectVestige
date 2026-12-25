// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "Engine/UserInterfaceSettings.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "Tests/VestigeTestSeatedFarmer.h"
#include "Player/VestigeKeyHints.h"
#include "Tests/VestigeWidgetLayout.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeFocusPromptWidget.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeMoneyWidget.h"
#include "UI/VestigeTargetCardView.h"

namespace VestigeHudLayoutTests
{
	/** Looser than a pixel: neighbouring rectangles that touch on an edge are not overlapping. */
	constexpr float OverlapTolerance = 0.5f;

	bool Overlap(const FSlateRect& A, const FSlateRect& B)
	{
		return A.Left < B.Right - OverlapTolerance && B.Left < A.Right - OverlapTolerance && A.Top < B.Bottom - OverlapTolerance
			&& B.Top < A.Bottom - OverlapTolerance;
	}

	/** The window's size in layout units for a viewport of PixelSize at UIScalePercent, as the game's viewport has it. */
	FVector2D WindowSizeInLayoutUnits(const FIntPoint& PixelSize, int32 UIScalePercent)
	{
		const float DpiScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(PixelSize) * UIScalePercent / 100.f;
		return FVector2D(PixelSize) / FMath::Max(DpiScale, UE_KINDA_SMALL_NUMBER);
	}

	/** What WBP_Hud authors for one size box: its width and height overrides and its canvas slot. */
	struct FAuthoredSlot
	{
		const UCanvasPanelSlot* Slot = nullptr;
		FAnchors Anchors;
		FVector2D Alignment = FVector2D::ZeroVector;
		FVector2D Position = FVector2D::ZeroVector;
		bool bAutoSize = false;
		float Width = 0.f;
		float Height = 0.f;

		bool SameExceptY(const FAuthoredSlot& Other) const
		{
			return Slot == Other.Slot && Anchors.Minimum.Equals(Other.Anchors.Minimum, 0.001f)
				&& Anchors.Maximum.Equals(Other.Anchors.Maximum, 0.001f) && Alignment.Equals(Other.Alignment, 0.001f)
				&& FMath::IsNearlyEqual(Position.X, Other.Position.X, 0.01) && bAutoSize == Other.bAutoSize
				&& FMath::IsNearlyEqual(Width, Other.Width, 0.01f) && FMath::IsNearlyEqual(Height, Other.Height, 0.01f);
		}
	};

	TEST_CLASS(HudLayout, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeHudWidget* Hud = nullptr;
		TSharedPtr<SWidget> SlateWidget;

		FAuthoredSlot ReadSlot(const TCHAR* SizeBoxName) const
		{
			FAuthoredSlot Authored;
			const USizeBox* Box = Cast<USizeBox>(Hud->GetWidgetFromName(SizeBoxName));
			const UCanvasPanelSlot* Slot = Box ? Cast<UCanvasPanelSlot>(Box->Slot) : nullptr;
			if (Slot)
			{
				Authored.Slot = Slot;
				Authored.Anchors = Slot->GetAnchors();
				Authored.Alignment = Slot->GetAlignment();
				Authored.Position = Slot->GetPosition();
				Authored.bAutoSize = Slot->GetAutoSize();
				Authored.Width = Box->GetWidthOverride();
				Authored.Height = Box->GetHeightOverride();
			}
			return Authored;
		}

		// Every test method gets its own HUD, so a size is never measured on geometry left from another size.
		BEFORE_EACH()
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(HudClass));
			Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Hud));
		}

		/**
		 * Lays the HUD out for a window of PixelSize at UIScalePercent and checks that no two parts overlap and all stay on screen,
		 * and that the area the focus prompt may stand in clears them all and holds the longest prompt.
		 */
		void CheckPartsDoNotOverlap(const FIntPoint& PixelSize, int32 UIScalePercent)
		{
			const float DpiScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(PixelSize) * UIScalePercent / 100.f;
			ASSERT_THAT(IsTrue(DpiScale > 0.f));
			const FVector2D WindowSize = FVector2D(PixelSize) / DpiScale;
			Hud->UpdateCardLayoutForTests(WindowSize);

			const TCHAR* Names[] = {TEXT("StatusCard"), TEXT("TargetCard"), TEXT("Hotbar"), TEXT("Compass")};
			TArray<const UWidget*> Parts;
			for (const TCHAR* Name : Names)
			{
				const UWidget* Part = Hud->GetWidgetFromName(Name);
				ASSERT_THAT(IsNotNull(Part));
				Parts.Add(Part);
			}

			UVestigeFocusPromptWidget* Prompt = Hud->GetFocusPrompt();
			ASSERT_THAT(IsNotNull(Prompt));
			Prompt->SetShown(true);
			Hud->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Buy Cabbage Seeds (40)"))},
				{FText::FromString(TEXT("Q / R")), FText::FromString(TEXT("Change"))});

			const TMap<const UWidget*, FSlateRect> Rects = VestigeWidgetLayout::ArrangeInWindow(*Hud, WindowSize, Parts);
			const FBox2D Area = Hud->GetPromptArea(WindowSize);
			const FSlateRect AreaRect(Area.Min.X, Area.Min.Y, Area.Max.X, Area.Max.Y);
			const FString At = FString::Printf(TEXT("at %dx%d, %d%%"), PixelSize.X, PixelSize.Y, UIScalePercent);
			ASSERT_THAT(IsTrue(Area.Min.X >= 0.0 && Area.Min.Y >= 0.0 && Area.Max.X <= WindowSize.X && Area.Max.Y <= WindowSize.Y,
				*(TEXT("The prompt area leaves the screen ") + At)));
			const FVector2D PromptSize = Prompt->GetDesiredSize();
			ASSERT_THAT(
				IsTrue(PromptSize.X > 0.0 && PromptSize.Y > 0.0 && PromptSize.X <= Area.GetSize().X && PromptSize.Y <= Area.GetSize().Y,
					*(TEXT("The prompt area doesn't hold the longest prompt ") + At)));
			for (int32 Index = 0; Index < Parts.Num(); ++Index)
			{
				const FSlateRect* Rect = Rects.Find(Parts[Index]);
				ASSERT_THAT(IsTrue(
					Rect != nullptr, *FString::Printf(TEXT("%s was not laid out at %dx%d"), Names[Index], PixelSize.X, PixelSize.Y)));
				const bool bInside = Rect->Left >= -OverlapTolerance && Rect->Top >= -OverlapTolerance
					&& Rect->Right <= WindowSize.X + OverlapTolerance && Rect->Bottom <= WindowSize.Y + OverlapTolerance;
				ASSERT_THAT(
					IsTrue(bInside, *FString::Printf(TEXT("%s leaves the screen at %dx%d"), Names[Index], PixelSize.X, PixelSize.Y)));
				ASSERT_THAT(IsFalse(Overlap(*Rect, AreaRect), *FString::Printf(TEXT("The prompt area reaches %s %s"), Names[Index], *At)));
				for (int32 Other = Index + 1; Other < Parts.Num(); ++Other)
				{
					const FSlateRect* OtherRect = Rects.Find(Parts[Other]);
					ASSERT_THAT(IsTrue(OtherRect != nullptr, *FString::Printf(TEXT("%s was not laid out"), Names[Other])));
					ASSERT_THAT(IsFalse(Overlap(*Rect, *OtherRect),
						*FString::Printf(TEXT("%s and %s overlap at %dx%d"), Names[Index], Names[Other], PixelSize.X, PixelSize.Y)));
				}
			}
		}

		/** The compass shows only with a zone and its panorama loaded, so a check that needs it runs once it is shown. */
		void WhenTheCompassShows(TFunction<void()> Check)
		{
			Spawner.InitializeGameSubsystems();
			SlateWidget = Hud->TakeWidget();
			ASSERT_THAT(IsNotNull(VestigeWidgetLayout::BringUpCompass(*Hud, Spawner.GetWorld())));
			const UVestigeCompassWidget* Compass = Cast<UVestigeCompassWidget>(Hud->GetWidgetFromName(TEXT("Compass")));
			ASSERT_THAT(IsNotNull(Compass));
			TestCommandBuilder
				.Until(
					TEXT("the compass loads its panorama"),
					[Compass]()
					{
						return Compass->GetVisibility() == ESlateVisibility::HitTestInvisible;
					},
					FTimespan::FromSeconds(15.0))
				.Then(MoveTemp(Check));
		}

		void CheckWhenTheCompassShows(const FIntPoint& PixelSize, int32 UIScalePercent)
		{
			WhenTheCompassShows(
				[this, PixelSize, UIScalePercent]()
				{
					CheckPartsDoNotOverlap(PixelSize, UIScalePercent);
				});
		}

		TEST_METHOD(ThePartsNeverOverlapAt1280x800) { CheckWhenTheCompassShows(FIntPoint(1280, 800), 100); }

		TEST_METHOD(ThePartsNeverOverlapAt1920x1080) { CheckWhenTheCompassShows(FIntPoint(1920, 1080), 100); }

		TEST_METHOD(ThePartsNeverOverlapAt150PercentOn1280x800) { CheckWhenTheCompassShows(FIntPoint(1280, 800), 150); }

		TEST_METHOD(ThePartsNeverOverlapAt60PercentOn1280x800) { CheckWhenTheCompassShows(FIntPoint(1280, 800), 60); }

		/**
		 * Whether the cards stand above the hotbar (rather than beside it) in a window of PixelSize at UIScalePercent, read from a
		 * HUD laid out for that window. A new HUD each time, so no rectangle comes from geometry painted at another size.
		 */
		void CheckCardsStandAboveTheHotbar(const FIntPoint& PixelSize, int32 UIScalePercent, bool bExpectedAbove)
		{
			Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), Hud->GetClass());
			ASSERT_THAT(IsNotNull(Hud));
			const FVector2D WindowSize = WindowSizeInLayoutUnits(PixelSize, UIScalePercent);
			SlateWidget = Hud->TakeWidget();
			Hud->UpdateCardLayoutForTests(WindowSize);
			const UWidget* Status = Hud->GetWidgetFromName(TEXT("StatusCard"));
			const UWidget* Target = Hud->GetWidgetFromName(TEXT("TargetCard"));
			const UWidget* Tray = Hud->GetWidgetFromName(TEXT("Hotbar"));
			ASSERT_THAT(IsTrue(Status && Target && Tray));
			const TMap<const UWidget*, FSlateRect> Rects = VestigeWidgetLayout::ArrangeInWindow(*Hud, WindowSize, {Status, Target, Tray});
			const FSlateRect* TrayRect = Rects.Find(Tray);
			ASSERT_THAT(IsTrue(TrayRect != nullptr));
			for (const UWidget* Card : {Status, Target})
			{
				const FSlateRect* Rect = Rects.Find(Card);
				const FString Where =
					FString::Printf(TEXT("%s at %dx%d, %d%%"), *Card->GetName(), PixelSize.X, PixelSize.Y, UIScalePercent);
				ASSERT_THAT(IsTrue(Rect != nullptr, *Where));
				const bool bAbove = Rect->Bottom <= TrayRect->Top + OverlapTolerance;
				ASSERT_THAT(IsTrue(bAbove == bExpectedAbove,
					*FString::Printf(TEXT("%s is %s the hotbar (card bottom %.1f, hotbar top %.1f)"), *Where,
						bAbove ? TEXT("above") : TEXT("beside"), Rect->Bottom, TrayRect->Top)));
			}
		}

		TEST_METHOD(TheCardsStackAboveTheHotbarOnlyWhenTheSideIsTooNarrow)
		{
			CheckCardsStandAboveTheHotbar(FIntPoint(1280, 800), 100, false);
			CheckCardsStandAboveTheHotbar(FIntPoint(1920, 1080), 100, false);
			CheckCardsStandAboveTheHotbar(FIntPoint(1280, 800), 150, true);
		}

		TEST_METHOD(TheCardsKeepTheirAuthoredSlotsAtEveryScale)
		{
			// Read before the first refresh: the Blueprint's values, not what a layout pass left.
			SlateWidget = Hud->TakeWidget();
			const FAuthoredSlot Status = ReadSlot(TEXT("StatusCardSize"));
			const FAuthoredSlot Target = ReadSlot(TEXT("TargetCardSize"));
			const FAuthoredSlot Tray = ReadSlot(TEXT("HotbarSize"));
			ASSERT_THAT(IsTrue(Status.Slot && Target.Slot && Tray.Slot));
			ASSERT_THAT(IsTrue(Status.Width > 0.f && Target.Width > 0.f && Tray.Width > 0.f && Tray.Height > 0.f));

			for (const FIntPoint PixelSize : {FIntPoint(1280, 800), FIntPoint(1920, 1080)})
			{
				for (const int32 UIScalePercent : {60, 100, 150})
				{
					Hud->UpdateCardLayoutForTests(WindowSizeInLayoutUnits(PixelSize, UIScalePercent));
					const FString Where = FString::Printf(TEXT("at %dx%d, %d%%"), PixelSize.X, PixelSize.Y, UIScalePercent);
					// Anchors, alignment, size and the side margin never change; a card's height above the edge changes only upward.
					const FAuthoredSlot StatusNow = ReadSlot(TEXT("StatusCardSize"));
					const FAuthoredSlot TargetNow = ReadSlot(TEXT("TargetCardSize"));
					const FAuthoredSlot TrayNow = ReadSlot(TEXT("HotbarSize"));
					ASSERT_THAT(IsTrue(Status.SameExceptY(StatusNow), *(TEXT("StatusCard ") + Where)));
					ASSERT_THAT(IsTrue(Target.SameExceptY(TargetNow), *(TEXT("TargetCard ") + Where)));
					ASSERT_THAT(IsTrue(Tray.SameExceptY(TrayNow), *(TEXT("Hotbar ") + Where)));
					ASSERT_THAT(IsNear(TrayNow.Position.Y, Tray.Position.Y, 0.01, *(TEXT("Hotbar ") + Where)));
					ASSERT_THAT(IsNear(StatusNow.Position.Y, TargetNow.Position.Y, 0.01, *Where));
					ASSERT_THAT(IsTrue(StatusNow.Position.Y <= Status.Position.Y + 0.01f, *Where));
				}
			}
		}

		TEST_METHOD(ARebuiltHudDoesNotRaiseStackedCardsTwice)
		{
			SlateWidget = Hud->TakeWidget();
			const FVector2D Stacking = WindowSizeInLayoutUnits(FIntPoint(1280, 800), 150);
			Hud->UpdateCardLayoutForTests(Stacking);
			const FAuthoredSlot Stacked = ReadSlot(TEXT("StatusCardSize"));
			const FAuthoredSlot StackedTarget = ReadSlot(TEXT("TargetCardSize"));
			ASSERT_THAT(IsTrue(Stacked.Slot != nullptr));

			// The Slate widget is rebuilt (a window change, a screen swap): NativeDestruct and NativeConstruct run again on the same widget.
			SlateWidget.Reset();
			SlateWidget = Hud->TakeWidget();
			Hud->UpdateCardLayoutForTests(Stacking);
			ASSERT_THAT(IsNear(ReadSlot(TEXT("StatusCardSize")).Position.Y, Stacked.Position.Y, 0.01));
			ASSERT_THAT(IsNear(ReadSlot(TEXT("TargetCardSize")).Position.Y, StackedTarget.Position.Y, 0.01));

			// And going back to a wide window puts them at the authored place, not at a place read while stacked.
			Hud->UpdateCardLayoutForTests(WindowSizeInLayoutUnits(FIntPoint(1920, 1080), 100));
			ASSERT_THAT(IsTrue(ReadSlot(TEXT("StatusCardSize")).Position.Y > Stacked.Position.Y + 1.f));
		}

		TEST_METHOD(TheWarningsRowTakesNoSpaceUntilAWarningShows)
		{
			SlateWidget = Hud->TakeWidget();
			const FVector2D WindowSize = WindowSizeInLayoutUnits(FIntPoint(1920, 1080), 100);
			const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(WindowSize);
			Window->SetContent(Hud->TakeWidget());
			Window->Resize(WindowSize);
			const UWidget* Warning = Hud->GetWidgetFromName(TEXT("StaminaWarningText"));
			ASSERT_THAT(IsNotNull(Warning));
			const UWidget* Row = Warning->GetParent();
			ASSERT_THAT(IsNotNull(Row));
			const TArray<const UWidget*> Parts = {Row};

			Hud->SetStamina(FText::FromString(TEXT("Stamina 50 / 100")), 50, 100, false, false);
			ASSERT_THAT(IsTrue(VestigeWidgetLayout::ArrangeAgain(Window, Parts).IsEmpty(), TEXT("The row takes space with no warning")));

			Hud->SetStamina(FText::FromString(TEXT("Stamina 0 / 100")), 0, 100, true, false);
			ASSERT_THAT(IsFalse(VestigeWidgetLayout::ArrangeAgain(Window, Parts).IsEmpty(), TEXT("The row takes no space with a warning")));

			Hud->SetStamina(FText::FromString(TEXT("Stamina 50 / 100")), 50, 100, false, true);
			ASSERT_THAT(IsFalse(VestigeWidgetLayout::ArrangeAgain(Window, Parts).IsEmpty(), TEXT("The row takes no space when exhausted")));

			Hud->SetStamina(FText::FromString(TEXT("Stamina 50 / 100")), 50, 100, false, false);
			ASSERT_THAT(
				IsTrue(VestigeWidgetLayout::ArrangeAgain(Window, Parts).IsEmpty(), TEXT("The row keeps its space after the warning ends")));
		}

		/**
		 * Gives the status and target cards longer text and lays the HUD out again in the same window: each card's bottom stays where
		 * it was, a card that needs the room grows upward, and none reaches the compass or leaves the screen.
		 */
		void CheckALongerTextGrowsTheCardsUpward(const FIntPoint& PixelSize, int32 UIScalePercent)
		{
			WhenTheCompassShows(
				[this, PixelSize, UIScalePercent]()
				{
					const FVector2D WindowSize = WindowSizeInLayoutUnits(PixelSize, UIScalePercent);
					const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(WindowSize);
					Window->SetContent(Hud->TakeWidget());
					Hud->UpdateCardLayoutForTests(WindowSize);
					Window->Resize(WindowSize);

					UTextBlock* StatusText = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("StatusText")));
					const UWidget* Status = Hud->GetWidgetFromName(TEXT("StatusCard"));
					const UWidget* Target = Hud->GetWidgetFromName(TEXT("TargetCard"));
					const UWidget* Compass = Hud->GetWidgetFromName(TEXT("Compass"));
					ASSERT_THAT(IsTrue(StatusText && Status && Target && Compass));
					const TArray<const UWidget*> Parts = {Status, Target, Compass};

					Hud->SetDateText(FText::FromString(TEXT("Spring, Day 3")));
					Hud->SetClockText(FText::FromString(TEXT("18:40")));
					Hud->SetTargetCard(FVestigeTargetCardView{FText::FromString(TEXT("Parsnip")), FText::FromString(TEXT("Growth 1/4"))});
					const TMap<const UWidget*, FSlateRect> Before = VestigeWidgetLayout::ArrangeAgain(Window, Parts);

					Hud->SetDateText(FText::FromString(TEXT("Fruehling, Tag 28, noch sieben Tage bis zum naechsten Markt am Fluss")));
					Hud->SetClockText(FText::FromString(TEXT("21:30")));
					Hud->SetTargetCard(FVestigeTargetCardView{FText::FromString(TEXT("Neighboring farm tile with a very long name")),
						FText::FromString(
							TEXT("Growth 2/3. No growth tonight: this plot needs 1 more watered night before it can grow, and the "
								 "water it holds will have dried out by morning if nobody comes by to refill it."))});
					const TMap<const UWidget*, FSlateRect> After = VestigeWidgetLayout::ArrangeAgain(Window, Parts);

					const FString Where = FString::Printf(TEXT("at %dx%d, %d%%"), PixelSize.X, PixelSize.Y, UIScalePercent);
					const FSlateRect* CompassRect = After.Find(Compass);
					ASSERT_THAT(IsTrue(CompassRect != nullptr, *(TEXT("The compass was not laid out ") + Where)));
					for (const UWidget* Card : {Status, Target})
					{
						const FSlateRect* Was = Before.Find(Card);
						const FSlateRect* Now = After.Find(Card);
						ASSERT_THAT(IsTrue(Was && Now, *(Card->GetName() + TEXT(" was not laid out ") + Where)));
						ASSERT_THAT(
							IsNear(Now->Bottom, Was->Bottom, OverlapTolerance, *(Card->GetName() + TEXT(" bottom moved ") + Where)));
						ASSERT_THAT(IsTrue(Now->Top <= Was->Top + OverlapTolerance, *(Card->GetName() + TEXT(" shrank ") + Where)));
						ASSERT_THAT(IsTrue(Now->Top >= -OverlapTolerance, *(Card->GetName() + TEXT(" leaves the screen ") + Where)));
						ASSERT_THAT(IsFalse(Overlap(*Now, *CompassRect), *(Card->GetName() + TEXT(" reaches the compass ") + Where)));
					}
					const FSlateRect& TargetBefore = Before.FindChecked(Target);
					const FSlateRect& TargetAfter = After.FindChecked(Target);
					ASSERT_THAT(IsTrue(TargetAfter.Top < TargetBefore.Top - OverlapTolerance,
						*FString::Printf(
							TEXT("The target card did not grow upward %s (%.1f to %.1f)"), *Where, TargetBefore.Top, TargetAfter.Top)));
				});
		}

		TEST_METHOD(ALongerTranslationGrowsTheCardUpward) { CheckALongerTextGrowsTheCardsUpward(FIntPoint(1280, 800), 100); }

		TEST_METHOD(ALongerTranslationGrowsTheCardUpwardWhenTheCardsAreStacked)
		{
			CheckALongerTextGrowsTheCardsUpward(FIntPoint(1280, 800), 150);
		}

		/**
		 * The heights of the stamina and coin lines with the given texts, in a new HUD laid out once for a window of PixelSize at 100%:
		 * a text block that wrapped remembers the width it had, so no text follows another in the same window.
		 */
		TOptional<TPair<float, float>> MeasureStaminaAndCoinLines(
			const FIntPoint& PixelSize, const FText& StaminaLine, const FText& CoinLine)
		{
			UVestigeHudWidget* Fresh = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), Hud->GetClass());
			const FVector2D WindowSize = WindowSizeInLayoutUnits(PixelSize, 100);
			const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(WindowSize);
			Window->SetContent(Fresh->TakeWidget());
			Fresh->UpdateCardLayoutForTests(WindowSize);
			Window->Resize(WindowSize);
			UTextBlock* Stamina = Cast<UTextBlock>(Fresh->GetWidgetFromName(TEXT("StaminaText")));
			const UUserWidget* MoneyLine = Cast<UUserWidget>(Fresh->GetWidgetFromName(TEXT("MoneyLine")));
			UTextBlock* Coins = MoneyLine ? Cast<UTextBlock>(MoneyLine->GetWidgetFromName(TEXT("MoneyText"))) : nullptr;
			if (!Stamina || !Coins)
			{
				return {};
			}
			Fresh->SetStamina(StaminaLine, 100, 100, false, false);
			Coins->SetText(CoinLine);
			const TArray<const UWidget*> Parts = {Stamina, Coins};
			const TMap<const UWidget*, FSlateRect> Rects = VestigeWidgetLayout::ArrangeAgain(Window, Parts);
			const FSlateRect* StaminaRect = Rects.Find(Stamina);
			const FSlateRect* CoinsRect = Rects.Find(Coins);
			if (!StaminaRect || !CoinsRect)
			{
				return {};
			}
			return TPair<float, float>(StaminaRect->Bottom - StaminaRect->Top, CoinsRect->Bottom - CoinsRect->Top);
		}

		/** HUDDesign: stamina and coins take one line each at 100%. A line is as tall as the same text block holding a single digit. */
		void CheckStaminaAndCoinsTakeOneLine(const FIntPoint& PixelSize)
		{
			const FText Digit = FText::FromString(TEXT("0"));
			const TOptional<TPair<float, float>> OneLine = MeasureStaminaAndCoinLines(PixelSize, Digit, Digit);
			ASSERT_THAT(IsTrue(OneLine.IsSet(), TEXT("The stamina and coin lines were not laid out")));
			const TOptional<TPair<float, float>> Stamina =
				MeasureStaminaAndCoinLines(PixelSize, FText::FromString(TEXT("Stamina 100 / 100")), Digit);
			ASSERT_THAT(IsTrue(Stamina.IsSet()));
			ASSERT_THAT(IsTrue(Stamina->Key <= OneLine->Key + OverlapTolerance,
				*FString::Printf(TEXT("The stamina line wraps at %dx%d (height %.1f against %.1f)"), PixelSize.X, PixelSize.Y, Stamina->Key,
					OneLine->Key)));

			// The wallet holds up to 999,999,999; a line that fits the largest amount fits every smaller one.
			for (const int32 Money : {250, 999999999})
			{
				const TOptional<TPair<float, float>> Coins =
					MeasureStaminaAndCoinLines(PixelSize, Digit, UVestigeMoneyWidget::FormatMoney(Money));
				ASSERT_THAT(IsTrue(Coins.IsSet()));
				ASSERT_THAT(IsTrue(Coins->Value <= OneLine->Value + OverlapTolerance,
					*FString::Printf(TEXT("The coin line wraps with %d coins at %dx%d (height %.1f against %.1f)"), Money, PixelSize.X,
						PixelSize.Y, Coins->Value, OneLine->Value)));
			}
		}

		TEST_METHOD(StaminaAndCoinsTakeOneLineAt1280x800) { CheckStaminaAndCoinsTakeOneLine(FIntPoint(1280, 800)); }

		TEST_METHOD(StaminaAndCoinsTakeOneLineAt1920x1080) { CheckStaminaAndCoinsTakeOneLine(FIntPoint(1920, 1080)); }

		/** Where the status card, its clock pill and its date lay out for one date, in a new HUD laid out once at 100%. */
		struct FStatusCardRects
		{
			FSlateRect Card;
			FSlateRect Pill;
			FSlateRect Date;
		};

		/** A new HUD each time: a text block that wrapped remembers the width it had. */
		TOptional<FStatusCardRects> MeasureStatusCard(const FIntPoint& PixelSize, const FText& Date)
		{
			UVestigeHudWidget* Fresh = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), Hud->GetClass());
			const FVector2D WindowSize = WindowSizeInLayoutUnits(PixelSize, 100);
			const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(WindowSize);
			Window->SetContent(Fresh->TakeWidget());
			Fresh->UpdateCardLayoutForTests(WindowSize);
			Window->Resize(WindowSize);
			const UWidget* Card = Fresh->GetWidgetFromName(TEXT("StatusCard"));
			const UWidget* Pill = Fresh->GetWidgetFromName(TEXT("ClockPill"));
			const UWidget* DateText = Fresh->GetWidgetFromName(TEXT("StatusText"));
			if (!Card || !Pill || !DateText)
			{
				return {};
			}
			Fresh->SetDateText(Date);
			Fresh->SetClockText(FText::FromString(TEXT("06:40")));
			const TMap<const UWidget*, FSlateRect> Rects = VestigeWidgetLayout::ArrangeAgain(Window, {Card, Pill, DateText});
			if (!Rects.Contains(Card) || !Rects.Contains(Pill) || !Rects.Contains(DateText))
			{
				return {};
			}
			return FStatusCardRects{Rects.FindChecked(Card), Rects.FindChecked(Pill), Rects.FindChecked(DateText)};
		}

		/** The frame's screws reach this far into each corner (SetUpHudCards.py); no text or pill may touch them. */
		static constexpr float ScrewReach = 46.f;

		void CheckTheClockPillClearsTheScrews(const FIntPoint& PixelSize)
		{
			const TOptional<FStatusCardRects> Rects = MeasureStatusCard(PixelSize, FText::FromString(TEXT("Summer, Day 28")));
			ASSERT_THAT(IsTrue(Rects.IsSet(), TEXT("The status card was not laid out")));
			const FString Where = FString::Printf(TEXT("at %dx%d"), PixelSize.X, PixelSize.Y);
			const FSlateRect& Card = Rects->Card;
			const FSlateRect TopLeft(Card.Left, Card.Top, Card.Left + ScrewReach, Card.Top + ScrewReach);
			const FSlateRect TopRight(Card.Right - ScrewReach, Card.Top, Card.Right, Card.Top + ScrewReach);
			for (const FSlateRect& Part : {Rects->Pill, Rects->Date})
			{
				ASSERT_THAT(IsFalse(Overlap(Part, TopLeft), *(TEXT("A part touches the top left screw ") + Where)));
				ASSERT_THAT(IsFalse(Overlap(Part, TopRight), *(TEXT("A part touches the top right screw ") + Where)));
			}
			ASSERT_THAT(IsFalse(Overlap(Rects->Pill, Rects->Date), TEXT("The clock pill and the date overlap")));
		}

		TEST_METHOD(TheClockPillClearsTheScrewsAt1280x800) { CheckTheClockPillClearsTheScrews(FIntPoint(1280, 800)); }

		TEST_METHOD(TheClockPillClearsTheScrewsAt1920x1080) { CheckTheClockPillClearsTheScrews(FIntPoint(1920, 1080)); }

		/** The longest English date takes one line, so the card keeps its minimum height on a normal day. */
		void CheckTheDateTakesOneLine(const FIntPoint& PixelSize)
		{
			const TOptional<FStatusCardRects> OneDigit = MeasureStatusCard(PixelSize, FText::FromString(TEXT("0")));
			const TOptional<FStatusCardRects> Longest = MeasureStatusCard(PixelSize, FText::FromString(TEXT("Summer, Day 28")));
			ASSERT_THAT(IsTrue(OneDigit.IsSet() && Longest.IsSet(), TEXT("The status card was not laid out")));
			const FString Where = FString::Printf(TEXT("at %dx%d"), PixelSize.X, PixelSize.Y);
			ASSERT_THAT(IsTrue(Longest->Date.GetSize().Y <= OneDigit->Date.GetSize().Y + OverlapTolerance, *(TEXT("It wraps ") + Where)));
			ASSERT_THAT(IsNear(Longest->Card.GetSize().Y, OneDigit->Card.GetSize().Y, OverlapTolerance, *(TEXT("The card grew ") + Where)));
		}

		TEST_METHOD(TheDateTakesOneLineAt1280x800) { CheckTheDateTakesOneLine(FIntPoint(1280, 800)); }

		TEST_METHOD(TheDateTakesOneLineAt1920x1080) { CheckTheDateTakesOneLine(FIntPoint(1920, 1080)); }

		/** A date that needs two lines grows the card upward and the pill goes with the card's top: its offset from the corner holds. */
		void CheckALongerDateTakesTwoLinesAtMost(const FIntPoint& PixelSize)
		{
			const TOptional<FStatusCardRects> OneLine = MeasureStatusCard(PixelSize, FText::FromString(TEXT("Summer, Day 28")));
			const TOptional<FStatusCardRects> Longer = MeasureStatusCard(PixelSize, FText::FromString(TEXT("Late Summer Harvest, Day 28")));
			ASSERT_THAT(IsTrue(OneLine.IsSet() && Longer.IsSet(), TEXT("The status card was not laid out")));
			const FString Where = FString::Printf(TEXT("at %dx%d"), PixelSize.X, PixelSize.Y);
			const float LineHeight = OneLine->Date.GetSize().Y;
			ASSERT_THAT(IsTrue(Longer->Date.GetSize().Y > LineHeight + OverlapTolerance, *(TEXT("The longer date did not wrap ") + Where)));
			ASSERT_THAT(IsTrue(Longer->Date.GetSize().Y <= 2.f * LineHeight + OverlapTolerance, *(TEXT("More than two lines ") + Where)));
			ASSERT_THAT(IsTrue(Longer->Card.GetSize().Y > OneLine->Card.GetSize().Y + OverlapTolerance, *(TEXT("No growth ") + Where)));
			ASSERT_THAT(IsNear(Longer->Pill.Left - Longer->Card.Left, OneLine->Pill.Left - OneLine->Card.Left, OverlapTolerance,
				*(TEXT("The pill moved sideways in the card ") + Where)));
			ASSERT_THAT(IsNear(Longer->Pill.Top - Longer->Card.Top, OneLine->Pill.Top - OneLine->Card.Top, OverlapTolerance,
				*(TEXT("The pill moved down from the card's top ") + Where)));
		}

		TEST_METHOD(ALongerDateTakesTwoLinesAtMostAt1280x800) { CheckALongerDateTakesTwoLinesAtMost(FIntPoint(1280, 800)); }

		TEST_METHOD(ALongerDateTakesTwoLinesAtMostAt1920x1080) { CheckALongerDateTakesTwoLinesAtMost(FIntPoint(1920, 1080)); }

		/**
		 * The tray's tabs for a held item with a long label, with the player seated: the tray rises to hold the two-line tab, and
		 * neither the tray nor a tab overlaps a card or leaves the screen. Measured with the long label put in hand after the
		 * first layout, as in play.
		 */
		void CheckTabsDoNotOverlap(const FIntPoint& PixelSize, int32 UIScalePercent)
		{
			Spawner.InitializeGameSubsystems();
			UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			const VestigeTestSeatedFarmer::FSeat Seat = VestigeTestSeatedFarmer::Seat(Spawner);
			UVestigeItemData& Long = Spawner.SpawnObject<UVestigeItemData>();
			Long.SetContentIdForTests(TEXT("Test.LongLabel"));
			Long.SetDisplayNameForTests(FText::FromString(TEXT("Extra Large Cabbage Seeds (10 days to ripen)")));
			Catalog->AddForTests(Long);
			FVestigeInventorySaveData Bag;
			Bag.Slots = {{1, Long.GetContentId(), 1}};
			ASSERT_THAT(IsTrue(Seat.Inventory->RestoreFromSaveData(Bag) == 0));
			Hud = CreateWidget<UVestigeHudWidget>(Seat.Controller, Hud->GetClass());
			ASSERT_THAT(IsNotNull(Hud));

			const float DpiScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(PixelSize) * UIScalePercent / 100.f;
			ASSERT_THAT(IsTrue(DpiScale > 0.f));
			const FVector2D WindowSize = FVector2D(PixelSize) / DpiScale;
			const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(WindowSize);
			Window->SetContent(Hud->TakeWidget());
			// After the widget is built, which finds the card slots the layout moves.
			Hud->UpdateCardLayoutForTests(WindowSize);
			Window->Resize(WindowSize);
			ASSERT_THAT(IsTrue(Seat.Inventory->SelectHotbarSlot(1)));

			const UUserWidget* Tray = Cast<UUserWidget>(Hud->GetWidgetFromName(TEXT("Hotbar")));
			ASSERT_THAT(IsNotNull(Tray));
			const TCHAR* Names[] = {TEXT("StatusCard"), TEXT("TargetCard")};
			TArray<const UWidget*> Cards;
			for (const TCHAR* Name : Names)
			{
				Cards.Add(Hud->GetWidgetFromName(Name));
				ASSERT_THAT(IsNotNull(Cards.Last()));
			}
			const UWidget* HeldTab = Tray->GetWidgetFromName(TEXT("HeldTab"));
			const UWidget* BagTab = Tray->GetWidgetFromName(TEXT("BagTab"));
			ASSERT_THAT(IsTrue(HeldTab && BagTab));
			TArray<const UWidget*> Parts = Cards;
			Parts.Append({Tray, HeldTab, BagTab});
			const TMap<const UWidget*, FSlateRect> Rects = VestigeWidgetLayout::ArrangeAgain(Window, Parts);

			const FString Where = FString::Printf(TEXT("at %dx%d, %d%%"), PixelSize.X, PixelSize.Y, UIScalePercent);
			for (const UWidget* Part : Parts)
			{
				const FSlateRect* Rect = Rects.Find(Part);
				ASSERT_THAT(IsTrue(Rect != nullptr, *(Part->GetName() + TEXT(" was not laid out ") + Where)));
				const bool bInside = Rect->Left >= -OverlapTolerance && Rect->Top >= -OverlapTolerance
					&& Rect->Right <= WindowSize.X + OverlapTolerance && Rect->Bottom <= WindowSize.Y + OverlapTolerance;
				ASSERT_THAT(IsTrue(bInside, *(Part->GetName() + TEXT(" leaves the screen ") + Where)));
			}

			// The tray must hold its tabs, and the cards must clear the tray and its tabs.
			const FSlateRect& TrayRect = Rects.FindChecked(Tray);
			for (const UWidget* Tab : {HeldTab, BagTab})
			{
				const FSlateRect& TabRect = Rects.FindChecked(Tab);
				ASSERT_THAT(IsTrue(TabRect.Top >= TrayRect.Top - OverlapTolerance,
					*FString::Printf(TEXT("%s rises %.1f above the tray's top, %s (tray height %.1f)"), *Tab->GetName(),
						TrayRect.Top - TabRect.Top, *Where, TrayRect.Bottom - TrayRect.Top)));
				for (const UWidget* Card : Cards)
				{
					const FSlateRect& CardRect = Rects.FindChecked(Card);
					const FString Message = FString::Printf(TEXT("%s [%.0f,%.0f,%.0f,%.0f] overlaps %s [%.0f,%.0f,%.0f,%.0f] %s"),
						*Tab->GetName(), TabRect.Left, TabRect.Top, TabRect.Right, TabRect.Bottom, *Card->GetName(), CardRect.Left,
						CardRect.Top, CardRect.Right, CardRect.Bottom, *Where);
					ASSERT_THAT(IsFalse(Overlap(TabRect, Rects.FindChecked(Card)), *Message));
				}
			}
			for (const UWidget* Card : Cards)
			{
				const FSlateRect& CardRect = Rects.FindChecked(Card);
				const FString Message = FString::Printf(TEXT("%s [%.0f,%.0f,%.0f,%.0f] overlaps the tray [%.0f,%.0f,%.0f,%.0f] %s"),
					*Card->GetName(), CardRect.Left, CardRect.Top, CardRect.Right, CardRect.Bottom, TrayRect.Left, TrayRect.Top,
					TrayRect.Right, TrayRect.Bottom, *Where);
				ASSERT_THAT(IsFalse(Overlap(TrayRect, CardRect), *Message));
			}
		}

		TEST_METHOD(TheTabsNeverOverlapTheCardsAt1280x800) { CheckTabsDoNotOverlap(FIntPoint(1280, 800), 100); }

		TEST_METHOD(TheTabsNeverOverlapTheCardsAt1920x1080) { CheckTabsDoNotOverlap(FIntPoint(1920, 1080), 100); }

		TEST_METHOD(TheTabsNeverOverlapTheCardsAt150PercentOn1280x800) { CheckTabsDoNotOverlap(FIntPoint(1280, 800), 150); }

		TEST_METHOD(TheCompassKeepsItsAuthoredWidthAtEveryScale)
		{
			SlateWidget = Hud->TakeWidget();
			const UWidget* Compass = Hud->GetWidgetFromName(TEXT("Compass"));
			ASSERT_THAT(IsNotNull(Compass));
			const UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(Compass->Slot);
			ASSERT_THAT(IsNotNull(Slot));
			const FVector2D AuthoredSize = Slot->GetSize();
			const FAnchors AuthoredAnchors = Slot->GetAnchors();
			const FVector2D AuthoredAlignment = Slot->GetAlignment();
			ASSERT_THAT(IsTrue(AuthoredSize.X > 0.f));
			const UVestigeCompassWidget* CompassWidget = Cast<UVestigeCompassWidget>(Compass);
			ASSERT_THAT(IsNotNull(CompassWidget));
			const UWidget* Marker = CompassWidget->GetWidgetFromName(TEXT("HeadingMarker"));
			const UWidget* Viewport = CompassWidget->GetWidgetFromName(TEXT("CompassViewport"));
			ASSERT_THAT(IsNotNull(Marker));
			ASSERT_THAT(IsNotNull(Viewport));
			const float Left = Cast<UCanvasPanelSlot>(Viewport->Slot)->GetOffsets().Left;
			for (const int32 UIScalePercent : {60, 100, 150})
			{
				Hud->UpdateCardLayoutForTests(FVector2D(1920.f, 1080.f) * 100.f / UIScalePercent);
				const FString Message = FString::Printf(TEXT("at %d%%"), UIScalePercent);
				ASSERT_THAT(IsNear(Slot->GetSize().X, AuthoredSize.X, 0.01, *Message));
				ASSERT_THAT(IsNear(Slot->GetSize().Y, AuthoredSize.Y, 0.01, *Message));
				ASSERT_THAT(IsNear(Slot->GetAnchors().Minimum.X, AuthoredAnchors.Minimum.X, 0.001, *Message));
				ASSERT_THAT(IsNear(Slot->GetAnchors().Minimum.Y, AuthoredAnchors.Minimum.Y, 0.001, *Message));
				ASSERT_THAT(IsNear(Slot->GetAnchors().Maximum.X, AuthoredAnchors.Maximum.X, 0.001, *Message));
				ASSERT_THAT(IsNear(Slot->GetAlignment().X, AuthoredAlignment.X, 0.001, *Message));
				ASSERT_THAT(IsNear(Slot->GetAlignment().Y, AuthoredAlignment.Y, 0.001, *Message));

				// A centred player puts the marker at the middle of the frame, whatever the interface scale.
				Hud->SetCompassView(0.f, 960.f, 1920.f);
				const UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(Marker->Slot);
				ASSERT_THAT(IsNotNull(MarkerSlot));
				ASSERT_THAT(IsNear(MarkerSlot->GetPosition().X, AuthoredSize.X / 2.0 - Left, 0.1, *Message));
			}
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
