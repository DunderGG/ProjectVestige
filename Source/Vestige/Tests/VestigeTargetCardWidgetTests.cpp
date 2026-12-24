// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "Engine/Texture2D.h"
#include "Player/VestigeKeyHints.h"
#include "Tests/VestigeTestTargetCard.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeTargetCardPresenter.h"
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
			View.Name = FText::FromString(TEXT("Tilled soil"));
			View.Note = FText::FromString(TEXT("Dry"));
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

		TEST_METHOD(ContaminationNamesComeFromTheListAndRepeatTheLast)
		{
			ASSERT_THAT(IsTrue(Card->GetContaminationName(0).IsEmpty()));
			ASSERT_THAT(IsTrue(Card->GetContaminationName(-1).IsEmpty()));
			ASSERT_THAT(AreEqual(Card->GetContaminationName(1).ToString(), FString(TEXT("Light contamination"))));
			ASSERT_THAT(AreEqual(Card->GetContaminationName(2).ToString(), FString(TEXT("Heavy contamination"))));
			ASSERT_THAT(AreEqual(Card->GetContaminationName(3).ToString(), FString(TEXT("Heavy contamination"))));
		}

		TEST_METHOD(TheContaminationLineShowsOnlyAboveZeroAndClearsWithTheNextCard)
		{
			FVestigeTargetCardView View;
			View.Name = FText::FromString(TEXT("Tilled soil"));
			View.Note = FText::FromString(TEXT("Dry"));
			Card->SetCard(View);
			ASSERT_THAT(IsTrue(Text(TEXT("TileText"))->GetVisibility() == ESlateVisibility::Collapsed));
			View.Contamination = 1;
			Card->SetCard(View);
			ASSERT_THAT(AreEqual(Text(TEXT("TileText"))->GetText().ToString(), FString(TEXT("Light contamination"))));
			ASSERT_THAT(IsTrue(Text(TEXT("TileText"))->GetVisibility() == ESlateVisibility::HitTestInvisible));
			View.Contamination = 2;
			Card->SetCard(View);
			ASSERT_THAT(AreEqual(Text(TEXT("TileText"))->GetText().ToString(), FString(TEXT("Heavy contamination"))));
			Card->SetCard(FVestigeTargetCardView());
			ASSERT_THAT(IsTrue(Text(TEXT("TileText"))->GetText().IsEmpty()));
			ASSERT_THAT(IsTrue(Text(TEXT("TileText"))->GetVisibility() == ESlateVisibility::Collapsed));
		}

		UWidget* Part(const TCHAR* PartName) const { return Card->GetWidgetFromName(PartName); }

		/** A view of a named target with the picture of an item that has Icon (null for none). */
		FVestigeTargetCardView ViewWithPicture(const TSoftObjectPtr<UTexture2D>& Icon)
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetIconForTests(Icon);
			FVestigeTargetCardView View;
			View.Name = FText::FromString(TEXT("Parsnip"));
			View.PictureItem = &Item;
			return View;
		}

		TEST_METHOD(WithoutAPictureTheTextUsesTheFullWidth)
		{
			FVestigeTargetCardView View;
			View.Name = FText::FromString(TEXT("Well"));
			Card->SetCard(View);
			ASSERT_THAT(IsTrue(Part(TEXT("PictureBox"))->GetVisibility() == ESlateVisibility::Collapsed));
			// An item with no icon of its own leaves no picture either.
			Card->SetCard(ViewWithPicture(TSoftObjectPtr<UTexture2D>()));
			ASSERT_THAT(IsTrue(Part(TEXT("PictureBox"))->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(AnIconAlreadyInMemoryShowsAtOnce)
		{
			UTexture2D* Texture = NewObject<UTexture2D>(GetTransientPackage());
			Card->SetCard(ViewWithPicture(TSoftObjectPtr<UTexture2D>(Texture)));
			ASSERT_THAT(IsTrue(Part(TEXT("PictureBox"))->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(IsTrue(Cast<UImage>(Part(TEXT("PictureIcon")))->GetBrush().GetResourceObject() == Texture));
		}

		TEST_METHOD(ALoadingPictureKeepsItsSpace)
		{
			// An icon that is not in memory (this path names nothing) is loading: hidden, so the text doesn't jump.
			const TSoftObjectPtr<UTexture2D> NotLoaded{FSoftObjectPath(TEXT("/Game/Vestige/Tests/T_NotInMemory.T_NotInMemory"))};
			Card->SetCard(ViewWithPicture(NotLoaded));
			ASSERT_THAT(IsTrue(Part(TEXT("PictureBox"))->GetVisibility() == ESlateVisibility::Hidden));
		}

		TEST_METHOD(TheNextCardWithoutAPictureCollapsesALoadingOne)
		{
			const TSoftObjectPtr<UTexture2D> NotLoaded{FSoftObjectPath(TEXT("/Game/Vestige/Tests/T_NotInMemory.T_NotInMemory"))};
			Card->SetCard(ViewWithPicture(NotLoaded));
			ASSERT_THAT(IsTrue(Part(TEXT("PictureBox"))->GetVisibility() == ESlateVisibility::Hidden));
			FVestigeTargetCardView Next;
			Next.Name = FText::FromString(TEXT("Bed"));
			Card->SetCard(Next);
			ASSERT_THAT(IsTrue(Part(TEXT("PictureBox"))->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(ANamedTargetWithNothingToSayShowsTheFillerUnlessThePromptSpeaks)
		{
			FVestigeTargetCardView View;
			View.Name = FText::FromString(TEXT("Crate"));
			Card->SetCard(View);
			ASSERT_THAT(AreEqual(Text(TEXT("TargetDetailsText"))->GetText().ToString(), FString(TEXT("No further details."))));
			// The prompt says what there is to say, in either order.
			Card->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Open"))});
			ASSERT_THAT(IsTrue(Text(TEXT("TargetDetailsText"))->GetVisibility() == ESlateVisibility::Collapsed));
			Card->SetPrompt(FVestigeKeyHint());
			ASSERT_THAT(AreEqual(Text(TEXT("TargetDetailsText"))->GetText().ToString(), FString(TEXT("No further details."))));
			Card->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Open"))});
			Card->SetCard(View);
			ASSERT_THAT(IsTrue(Text(TEXT("TargetDetailsText"))->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(ACardWithNoNameNeedsNoFiller)
		{
			Card->SetCard(FVestigeTargetCardView());
			ASSERT_THAT(IsTrue(Text(TEXT("TargetDetailsText"))->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(TheNoteTakesTheWaterColourOnlyWhileTheTileIsWatered)
		{
			FVestigeTargetCardView View;
			View.Name = FText::FromString(TEXT("Tilled soil"));
			View.Note = FText::FromString(TEXT("Dry"));
			Card->SetCard(View);
			const FSlateColor Plain = Text(TEXT("TargetNoteText"))->GetColorAndOpacity();
			View.Note = FText::FromString(TEXT("Water 1"));
			View.bWatered = true;
			Card->SetCard(View);
			ASSERT_THAT(IsTrue(Text(TEXT("TargetNoteText"))->GetColorAndOpacity() != Plain));
			View.bWatered = false;
			Card->SetCard(View);
			ASSERT_THAT(IsTrue(Text(TEXT("TargetNoteText"))->GetColorAndOpacity() == Plain));
		}

		TEST_METHOD(TheTextColourStylesTheNameDetailsNoteAndPrompt)
		{
			const FLinearColor Sentinel(1.f, 0.f, 1.f);
			const FStructProperty* ColorProperty = CastField<FStructProperty>(Card->GetClass()->FindPropertyByName(TEXT("TextColor")));
			ASSERT_THAT(IsNotNull(ColorProperty));
			*ColorProperty->ContainerPtrToValuePtr<FLinearColor>(Card) = Sentinel;
			// Building the widget runs its pre-construct, as the designer preview and the game do.
			Card->TakeWidget();
			for (const TCHAR* PartName : {TEXT("TargetNameText"), TEXT("TargetDetailsText"), TEXT("TargetNoteText"), TEXT("PromptKeyText"),
					 TEXT("PromptActionText"), TEXT("StepKeyText"), TEXT("StepActionText")})
			{
				ASSERT_THAT(IsNotNull(Text(PartName)));
				ASSERT_THAT(IsTrue(Text(PartName)->GetColorAndOpacity().GetSpecifiedColor() == Sentinel, PartName));
			}
			// The contamination line keeps a colour of its own.
			ASSERT_THAT(IsTrue(Text(TEXT("TileText"))->GetColorAndOpacity().GetSpecifiedColor() != Sentinel));
		}

		TEST_METHOD(AHintWithoutAKeyShowsNoCap)
		{
			Card->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Open"))});
			ASSERT_THAT(IsTrue(Part(TEXT("PromptKeyCap"))->GetVisibility() == ESlateVisibility::HitTestInvisible));
			Card->SetPrompt({FText(), FText::FromString(TEXT("Walk closer"))});
			ASSERT_THAT(IsTrue(Part(TEXT("PromptKeyCap"))->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(Part(TEXT("PromptBox"))->GetVisibility() == ESlateVisibility::HitTestInvisible));
		}

		TEST_METHOD(WaterIsNamedByLevel)
		{
			ASSERT_THAT(AreEqual(FVestigeTargetCardPresenter::FormatWater(0).ToString(), FString(TEXT("Dry"))));
			ASSERT_THAT(AreEqual(FVestigeTargetCardPresenter::FormatWater(-1).ToString(), FString(TEXT("Dry"))));
			ASSERT_THAT(AreEqual(FVestigeTargetCardPresenter::FormatWater(3).ToString(), FString(TEXT("Water 3"))));
		}

		TEST_METHOD(TheStepHintShowsUnderThePromptAndCollapsesWithoutAKey)
		{
			const UWidget* StepBox = Part(TEXT("StepBox"));
			ASSERT_THAT(IsNotNull(StepBox));
			const FVestigeKeyHint Buy{FText::FromString(TEXT("F")), FText::FromString(TEXT("Buy"))};

			Card->SetPrompt(Buy, {FText::FromString(TEXT("Q / R")), FText::FromString(TEXT("Change"))});
			ASSERT_THAT(IsTrue(StepBox->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(AreEqual(Text(TEXT("StepKeyText"))->GetText().ToString(), FString(TEXT("Q / R"))));
			ASSERT_THAT(AreEqual(Text(TEXT("StepActionText"))->GetText().ToString(), FString(TEXT("Change"))));

			// The next target has nothing to step through.
			Card->SetPrompt(Buy);
			ASSERT_THAT(IsTrue(StepBox->GetVisibility() == ESlateVisibility::Collapsed));
			// With no key there is nothing to press.
			Card->SetPrompt(Buy, {FText(), FText::FromString(TEXT("Change"))});
			ASSERT_THAT(IsTrue(StepBox->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(TheStepHintIsHeldWithThePrompt)
		{
			const UWidget* StepBox = Part(TEXT("StepBox"));
			ASSERT_THAT(IsNotNull(StepBox));
			const FVestigeKeyHint Buy{FText::FromString(TEXT("F")), FText::FromString(TEXT("Buy"))};
			const FVestigeKeyHint Change{FText::FromString(TEXT("Q / R")), FText::FromString(TEXT("Change"))};

			Card->SetPromptHidden(true);
			Card->SetPrompt(Buy, Change);
			ASSERT_THAT(IsTrue(StepBox->GetVisibility() == ESlateVisibility::Collapsed));
			Card->SetPromptHidden(false);
			ASSERT_THAT(IsTrue(StepBox->GetVisibility() == ESlateVisibility::HitTestInvisible));
			Card->SetPromptHidden(true);
			ASSERT_THAT(IsTrue(StepBox->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(ThePromptShowsOnlyWithATextAndNoHold)
		{
			const UWidget* PromptBox = Card->GetWidgetFromName(TEXT("PromptBox"));
			ASSERT_THAT(IsNotNull(PromptBox));
			Card->SetPrompt(FVestigeKeyHint());
			ASSERT_THAT(IsTrue(PromptBox->GetVisibility() == ESlateVisibility::Collapsed));
			Card->SetPromptHidden(true);
			Card->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Sleep"))});
			ASSERT_THAT(IsTrue(PromptBox->GetVisibility() == ESlateVisibility::Collapsed));
			Card->SetPromptHidden(false);
			ASSERT_THAT(IsTrue(PromptBox->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(AreEqual(Text(TEXT("PromptKeyText"))->GetText().ToString(), FString(TEXT("F"))));
			ASSERT_THAT(AreEqual(Text(TEXT("PromptActionText"))->GetText().ToString(), FString(TEXT("Sleep"))));
			Card->SetPrompt(FVestigeKeyHint());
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

		TEST_METHOD(TheHudForwardsTheContaminationAndThePrompt)
		{
			FVestigeTargetCardView View;
			View.Name = FText::FromString(TEXT("Tilled soil"));
			View.Contamination = 2;
			Hud->SetTargetCard(View);
			ASSERT_THAT(AreEqual(Text(TEXT("TileText"))->GetText().ToString(), FString(TEXT("Heavy contamination"))));
			Hud->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Open"))},
				{FText::FromString(TEXT("Q / R")), FText::FromString(TEXT("Change"))});
			ASSERT_THAT(AreEqual(Text(TEXT("PromptActionText"))->GetText().ToString(), FString(TEXT("Open"))));
			ASSERT_THAT(AreEqual(Text(TEXT("StepActionText"))->GetText().ToString(), FString(TEXT("Change"))));
		}
	};
}

#endif
