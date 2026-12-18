// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/TextBlock.h"
#include "CQTest.h"
#include "Tests/VestigeTestTargetCard.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeTargetCardView.h"
#include "UI/VestigeTargetCardWidget.h"

namespace VestigeTargetCardWidgetTests
{
	const TCHAR* const CardWidgetPath = TEXT("/Game/Vestige/UI/WBP_TargetCard.WBP_TargetCard_C");
	const TCHAR* const HudWidgetPath = TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C");

	/** The card's own rules, on a WBP_TargetCard of its own. */
	TEST_CLASS(TargetCardWidget, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeTargetCardWidget* Card = nullptr;

		BEFORE_EACH()
		{
			UClass* CardClass = LoadClass<UVestigeTargetCardWidget>(nullptr, CardWidgetPath);
			ASSERT_THAT(IsNotNull(CardClass));
			Card = CreateWidget<UVestigeTargetCardWidget>(&Spawner.GetWorld(), CardClass);
			ASSERT_THAT(IsNotNull(Card));
		}

		UTextBlock* Text(const TCHAR* PartName) const { return Cast<UTextBlock>(Card->GetWidgetFromName(PartName)); }

		TEST_METHOD(ACardShowsItsNameAndDetails)
		{
			FVestigeTargetCardView View;
			View.Name = FText::FromString(TEXT("Parsnip"));
			View.Details = FText::FromString(TEXT("Grows tonight"));
			Card->SetCard(View);
			ASSERT_THAT(AreEqual(Text(TEXT("TargetNameText"))->GetText().ToString(), FString(TEXT("Parsnip"))));
			ASSERT_THAT(AreEqual(Text(TEXT("TargetDetailsText"))->GetText().ToString(), FString(TEXT("Grows tonight"))));
			ASSERT_THAT(IsTrue(Text(TEXT("TargetNameText"))->GetVisibility() == ESlateVisibility::HitTestInvisible));
		}

		TEST_METHOD(AnEmptyLineCollapses)
		{
			FVestigeTargetCardView View;
			View.Name = FText::FromString(TEXT("Parsnip"));
			Card->SetCard(View);
			ASSERT_THAT(IsTrue(Text(TEXT("TargetDetailsText"))->GetVisibility() == ESlateVisibility::Collapsed));
			Card->SetCard(FVestigeTargetCardView());
			ASSERT_THAT(IsTrue(Text(TEXT("TargetNameText"))->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(AnIdleNoteIsFieldNotes)
		{
			Card->SetIdleText(FText::FromString(TEXT("Rain tonight.")));
			ASSERT_THAT(AreEqual(Text(TEXT("TargetNameText"))->GetText().ToString(), FString(TEXT("Field notes"))));
			ASSERT_THAT(AreEqual(Text(TEXT("TargetDetailsText"))->GetText().ToString(), FString(TEXT("Rain tonight."))));
			Card->SetIdleText(FText::GetEmpty());
			ASSERT_THAT(IsTrue(Text(TEXT("TargetNameText"))->GetText().IsEmpty()));
		}

		TEST_METHOD(TheWaterAndContaminationLinesAreSeparateAndClearWithTheNextCard)
		{
			Card->SetTileStatus(0, 0);
			ASSERT_THAT(AreEqual(Text(TEXT("WaterText"))->GetText().ToString(), FString(TEXT("Dry"))));
			ASSERT_THAT(AreEqual(Text(TEXT("TileText"))->GetText().ToString(), FString(TEXT("Clean"))));
			ASSERT_THAT(IsTrue(Text(TEXT("WaterText"))->GetVisibility() == ESlateVisibility::HitTestInvisible));
			Card->SetTileStatus(2, 0);
			ASSERT_THAT(AreEqual(Text(TEXT("WaterText"))->GetText().ToString(), FString(TEXT("Water 2"))));
			ASSERT_THAT(AreEqual(Text(TEXT("TileText"))->GetText().ToString(), FString(TEXT("Clean"))));
			Card->SetTileStatus(2, 1);
			ASSERT_THAT(AreEqual(Text(TEXT("WaterText"))->GetText().ToString(), FString(TEXT("Water 2"))));
			ASSERT_THAT(AreEqual(Text(TEXT("TileText"))->GetText().ToString(), FString(TEXT("Light contamination"))));
			Card->SetTileStatus(7, 2);
			ASSERT_THAT(AreEqual(Text(TEXT("WaterText"))->GetText().ToString(), FString(TEXT("Water 7"))));
			ASSERT_THAT(AreEqual(Text(TEXT("TileText"))->GetText().ToString(), FString(TEXT("Heavy contamination"))));
			Card->SetCard(FVestigeTargetCardView());
			ASSERT_THAT(IsTrue(Text(TEXT("WaterText"))->GetText().IsEmpty()));
			ASSERT_THAT(IsTrue(Text(TEXT("TileText"))->GetText().IsEmpty()));
			ASSERT_THAT(IsTrue(Text(TEXT("WaterText"))->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(Text(TEXT("TileText"))->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(WaterAndContaminationAreNamedByLevel)
		{
			ASSERT_THAT(AreEqual(UVestigeTargetCardWidget::FormatWater(0).ToString(), FString(TEXT("Dry"))));
			ASSERT_THAT(AreEqual(UVestigeTargetCardWidget::FormatWater(-1).ToString(), FString(TEXT("Dry"))));
			ASSERT_THAT(AreEqual(UVestigeTargetCardWidget::FormatWater(3).ToString(), FString(TEXT("Water 3"))));
			ASSERT_THAT(AreEqual(UVestigeTargetCardWidget::FormatContamination(0).ToString(), FString(TEXT("Clean"))));
			ASSERT_THAT(AreEqual(UVestigeTargetCardWidget::FormatContamination(-1).ToString(), FString(TEXT("Clean"))));
			ASSERT_THAT(AreEqual(UVestigeTargetCardWidget::FormatContamination(1).ToString(), FString(TEXT("Light contamination"))));
			ASSERT_THAT(AreEqual(UVestigeTargetCardWidget::FormatContamination(2).ToString(), FString(TEXT("Heavy contamination"))));
			ASSERT_THAT(AreEqual(UVestigeTargetCardWidget::FormatContamination(3).ToString(), FString(TEXT("Heavy contamination"))));
		}

		TEST_METHOD(ThePromptShowsOnlyWithATextAndNoHold)
		{
			const UWidget* PromptBox = Card->GetWidgetFromName(TEXT("PromptBox"));
			ASSERT_THAT(IsNotNull(PromptBox));
			Card->SetPromptText(FText::GetEmpty());
			ASSERT_THAT(IsTrue(PromptBox->GetVisibility() == ESlateVisibility::Collapsed));
			Card->SetPromptHidden(true);
			Card->SetPromptText(FText::FromString(TEXT("F Sleep")));
			ASSERT_THAT(IsTrue(PromptBox->GetVisibility() == ESlateVisibility::Collapsed));
			Card->SetPromptHidden(false);
			ASSERT_THAT(IsTrue(PromptBox->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(AreEqual(Text(TEXT("PromptText"))->GetText().ToString(), FString(TEXT("F Sleep"))));
			Card->SetPromptText(FText::GetEmpty());
			ASSERT_THAT(IsTrue(PromptBox->GetVisibility() == ESlateVisibility::Collapsed));
			// A hold that lets go doesn't show an empty prompt.
			Card->SetPromptHidden(true);
			Card->SetPromptHidden(false);
			ASSERT_THAT(IsTrue(PromptBox->GetVisibility() == ESlateVisibility::Collapsed));
		}
	};

	/** Only that the HUD widget forwards to its card; the rules are the card's. */
	TEST_CLASS(TargetCardWiring, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeHudWidget* Hud = nullptr;

		BEFORE_EACH()
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, HudWidgetPath);
			ASSERT_THAT(IsNotNull(HudClass));
			Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Hud));
		}

		UTextBlock* Text(const TCHAR* PartName) const { return Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Hud, PartName)); }

		TEST_METHOD(TheHudForwardsTheCardAndTheIdleNote)
		{
			FVestigeTargetCardView View;
			View.Name = FText::FromString(TEXT("Well"));
			View.Details = FText::FromString(TEXT("Fills a watering can."));
			Hud->SetTargetCard(View);
			ASSERT_THAT(AreEqual(Text(TEXT("TargetNameText"))->GetText().ToString(), FString(TEXT("Well"))));
			ASSERT_THAT(AreEqual(Text(TEXT("TargetDetailsText"))->GetText().ToString(), FString(TEXT("Fills a watering can."))));
			Hud->SetIdleCardText(FText::FromString(TEXT("A tip.")));
			ASSERT_THAT(AreEqual(Text(TEXT("TargetNameText"))->GetText().ToString(), FString(TEXT("Field notes"))));
		}

		TEST_METHOD(TheHudForwardsTheTileStatusAndThePrompt)
		{
			Hud->SetTileStatus(0, 2);
			ASSERT_THAT(AreEqual(Text(TEXT("WaterText"))->GetText().ToString(), FString(TEXT("Dry"))));
			ASSERT_THAT(AreEqual(Text(TEXT("TileText"))->GetText().ToString(), FString(TEXT("Heavy contamination"))));
			Hud->SetPromptText(FText::FromString(TEXT("F Open")));
			ASSERT_THAT(AreEqual(Text(TEXT("PromptText"))->GetText().ToString(), FString(TEXT("F Open"))));
		}
	};
}

#endif
