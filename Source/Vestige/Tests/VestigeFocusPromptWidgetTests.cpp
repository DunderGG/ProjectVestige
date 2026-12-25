// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ActorTestSpawner.h"
#include "Components/TextBlock.h"
#include "CQTest.h"
#include "Player/VestigeKeyHints.h"
#include "UI/VestigeFocusPromptWidget.h"
#include "UI/VestigeHudWidget.h"
#include "UObject/UnrealType.h"
#include "Widgets/SWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeFocusPromptWidgetTests
{
	/** The plate's own rules, on a WBP_FocusPrompt of its own. Where and whether it stands is Vestige.FocusMarker's. */
	TEST_CLASS(FocusPrompt, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeFocusPromptWidget* Prompt = nullptr;

		const FVestigeKeyHint Buy{FText::FromString(TEXT("F")), FText::FromString(TEXT("Buy"))};
		const FVestigeKeyHint Change{FText::FromString(TEXT("Q / R")), FText::FromString(TEXT("Change"))};

		BEFORE_EACH()
		{
			UClass* PromptClass = LoadClass<UVestigeFocusPromptWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_FocusPrompt.WBP_FocusPrompt_C"));
			ASSERT_THAT(IsNotNull(PromptClass));
			Prompt = CreateWidget<UVestigeFocusPromptWidget>(&Spawner.GetWorld(), PromptClass);
			ASSERT_THAT(IsNotNull(Prompt));
		}

		UWidget* Part(const TCHAR* PartName) const { return Prompt->GetWidgetFromName(PartName); }
		UTextBlock* Text(const TCHAR* PartName) const { return Cast<UTextBlock>(Part(PartName)); }

		TEST_METHOD(ThePromptShowsOnlyWithATextWhenAskedTo)
		{
			ASSERT_THAT(IsTrue(Prompt->GetVisibility() == ESlateVisibility::Collapsed));
			Prompt->SetShown(true);
			// Asked to show with nothing to say.
			ASSERT_THAT(IsTrue(Prompt->GetVisibility() == ESlateVisibility::Collapsed));
			// The words may come after.
			Prompt->SetPrompt(Buy, {});
			ASSERT_THAT(IsTrue(Prompt->GetVisibility() == ESlateVisibility::HitTestInvisible));
			Prompt->SetShown(false);
			Prompt->SetPrompt(Buy, Change);
			ASSERT_THAT(IsTrue(Prompt->GetVisibility() == ESlateVisibility::Collapsed));
			Prompt->SetShown(true);
			Prompt->SetPrompt(FVestigeKeyHint(), {});
			ASSERT_THAT(IsTrue(Prompt->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(AHintWithoutAKeyShowsNoCap)
		{
			ASSERT_THAT(IsNotNull(Part(TEXT("PromptKeyCap"))));
			Prompt->SetPrompt(Buy, {});
			ASSERT_THAT(IsTrue(Part(TEXT("PromptKeyCap"))->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(AreEqual(Text(TEXT("PromptKeyText"))->GetText().ToString(), FString(TEXT("F"))));
			ASSERT_THAT(AreEqual(Text(TEXT("PromptActionText"))->GetText().ToString(), FString(TEXT("Buy"))));
			Prompt->SetPrompt({FText(), FText::FromString(TEXT("Walk closer"))}, {});
			ASSERT_THAT(IsTrue(Part(TEXT("PromptKeyCap"))->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(TheStepHintCollapsesWithoutAKey)
		{
			const UWidget* StepBox = Part(TEXT("StepBox"));
			ASSERT_THAT(IsNotNull(StepBox));
			Prompt->SetPrompt(Buy, Change);
			ASSERT_THAT(IsTrue(StepBox->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(AreEqual(Text(TEXT("StepKeyText"))->GetText().ToString(), FString(TEXT("Q / R"))));
			ASSERT_THAT(AreEqual(Text(TEXT("StepActionText"))->GetText().ToString(), FString(TEXT("Change"))));
			// The next target has nothing to step through.
			Prompt->SetPrompt(Buy, {});
			ASSERT_THAT(IsTrue(StepBox->GetVisibility() == ESlateVisibility::Collapsed));
			// With no key there is nothing to press.
			Prompt->SetPrompt(Buy, {FText(), FText::FromString(TEXT("Change"))});
			ASSERT_THAT(IsTrue(StepBox->GetVisibility() == ESlateVisibility::Collapsed));
		}

		/** The marker places the plate by this size at once, so it must be right without waiting for a layout. */
		TEST_METHOD(ALongVerbWraps)
		{
			const TSharedRef<SWidget> SlateView = Prompt->TakeWidget();
			static_cast<void>(SlateView);
			Prompt->SetShown(true);
			Prompt->SetPrompt(Buy, {});
			const FVector2D Short = Prompt->GetDesiredSize();
			Prompt->SetPrompt({Buy.Key,
								  FText::FromString(TEXT("Buy the extraordinarily long named heirloom seeds of the river market, a whole "
														 "packet of them, and carry them home before the evening comes (400)"))},
				{});
			const FVector2D Long = Prompt->GetDesiredSize();
			ASSERT_THAT(IsTrue(Short.X > 0.0 && Short.Y > 0.0));
			ASSERT_THAT(IsTrue(Long.Y > 2.0 * Short.Y - 20.0, TEXT("no extra lines")));
			// A quarter of the 1920 wide layout.
			ASSERT_THAT(IsTrue(Long.X < 480.0, TEXT("too wide")));
		}

		TEST_METHOD(TheTextsReadAt1280x800)
		{
			// At the 1920x1080 authoring baseline, 18 units scales to 12 at 1280x800, as the cards' texts.
			constexpr float SmallestSize = 18.f;
			ASSERT_THAT(IsNotNull(Prompt->WidgetTree));
			int32 Texts = 0;
			FString TooSmall;
			Prompt->WidgetTree->ForEachWidget(
				[&Texts, &TooSmall](UWidget* Child)
				{
					if (const UTextBlock* Block = Cast<UTextBlock>(Child))
					{
						++Texts;
						if (Block->GetFont().Size < SmallestSize)
						{
							TooSmall += Block->GetName() + TEXT(" ");
						}
					}
				});
			ASSERT_THAT(IsTrue(Texts > 0));
			ASSERT_THAT(IsTrue(TooSmall.IsEmpty(), *TooSmall));
		}

		TEST_METHOD(TheTextColourStylesEveryText)
		{
			const FLinearColor Sentinel(1.f, 0.f, 1.f);
			const FStructProperty* ColorProperty = CastField<FStructProperty>(Prompt->GetClass()->FindPropertyByName(TEXT("TextColor")));
			ASSERT_THAT(IsNotNull(ColorProperty));
			*ColorProperty->ContainerPtrToValuePtr<FLinearColor>(Prompt) = Sentinel;
			// Building the widget runs its pre-construct, as the designer preview and the game do.
			Prompt->TakeWidget();
			for (const TCHAR* PartName : {TEXT("PromptKeyText"), TEXT("PromptActionText"), TEXT("StepKeyText"), TEXT("StepActionText")})
			{
				ASSERT_THAT(IsNotNull(Text(PartName)));
				ASSERT_THAT(IsTrue(Text(PartName)->GetColorAndOpacity().GetSpecifiedColor() == Sentinel, PartName));
			}
		}

		TEST_METHOD(TheHudForwardsThePromptToItsFocusPrompt)
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(HudClass));
			UVestigeHudWidget* Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Hud));
			Prompt = Hud->GetFocusPrompt();
			ASSERT_THAT(IsNotNull(Prompt));

			Hud->SetPrompt(Buy, Change);

			ASSERT_THAT(AreEqual(Text(TEXT("PromptActionText"))->GetText().ToString(), FString(TEXT("Buy"))));
			ASSERT_THAT(AreEqual(Text(TEXT("StepActionText"))->GetText().ToString(), FString(TEXT("Change"))));
		}
	};
}

#endif
