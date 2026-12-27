// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ActorTestSpawner.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Content/VestigeZoneData.h"
#include "CQTest.h"
#include "Engine/Texture2D.h"
#include "Tests/VestigeWidgetLayout.h"
#include "Tests/VestigeTestTargetCard.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeHudWidget.h"

namespace VestigeHudCompositionTests
{
	bool UsesTexture(const UImage* Image, const UTexture2D* ExpectedTexture)
	{
		return Image && ExpectedTexture && Image->GetBrush().GetResourceObject() == ExpectedTexture;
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

		TEST_METHOD(CompassPanoramasUseTheSelectedZoneTexture)
		{
			Spawner.InitializeGameSubsystems();
			SlateWidget = Hud->TakeWidget();
			ASSERT_THAT(IsTrue(SlateWidget.IsValid()));
			const UVestigeZoneData* Zone = VestigeWidgetLayout::BringUpCompass(*Hud, Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Zone));
			UVestigeCompassWidget* Compass = Cast<UVestigeCompassWidget>(Hud->GetWidgetFromName(TEXT("Compass")));
			UImage* PanoramaA = Compass ? Cast<UImage>(Compass->GetWidgetFromName(TEXT("PanoramaA"))) : nullptr;
			UImage* PanoramaB = Compass ? Cast<UImage>(Compass->GetWidgetFromName(TEXT("PanoramaB"))) : nullptr;
			ASSERT_THAT(IsTrue(Compass && PanoramaA && PanoramaB));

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

		/** The hotbar's frame disappears with its contents when a screen is open. */
		void CheckControlsVisibility(bool bHidden)
		{
			const UWidget* Tray = Hud->GetWidgetFromName(TEXT("Hotbar"));
			ASSERT_THAT(IsNotNull(Tray));
			const ESlateVisibility Expected = bHidden ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible;
			ASSERT_THAT(IsTrue(Tray->GetVisibility() == Expected));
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
			// The pause menu keeps them hidden while the settings open and close over it.
			Hud->SetPauseMenuOpen(true);
			CheckControlsVisibility(true);
			Hud->SetSettingsOpen(true);
			Hud->SetSettingsOpen(false);
			CheckControlsVisibility(true);
			Hud->SetPauseMenuOpen(false);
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
			const UTextBlock* TargetName = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Hud, TEXT("TargetNameText")));
			const UTextBlock* TileText = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Hud, TEXT("TileText")));
			const UTextBlock* ClockText = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("ClockText")));
			ASSERT_THAT(IsTrue(IsInside(StatusText, Status)));
			ASSERT_THAT(IsTrue(IsInside(ClockText, Status)));
			ASSERT_THAT(IsTrue(IsInside(StaminaText, Status)));
			// The target card's lines are in the card widget's own tree.
			const UUserWidget* TargetCard = Cast<UUserWidget>(Target);
			ASSERT_THAT(IsNotNull(TargetCard));
			ASSERT_THAT(IsTrue(TargetName && TargetName->GetTypedOuter<UUserWidget>() == TargetCard));
			ASSERT_THAT(IsTrue(TileText && TileText->GetTypedOuter<UUserWidget>() == TargetCard));
			ASSERT_THAT(IsNotNull(Hud->GetWidgetFromName(TEXT("Hotbar"))));

			// At the 1920x1080 authoring baseline, 18 units scales to 12 at 1280x800.
			constexpr float MinimumCardFontSize = 18.f;
			FString TooSmall;
			const auto CheckFontSize = [&TooSmall](UWidget* Child)
			{
				const UTextBlock* Text = Cast<UTextBlock>(Child);
				if (Text && Text->GetFont().Size < MinimumCardFontSize)
				{
					TooSmall += Text->GetName() + TEXT(" ");
				}
			};
			Hud->WidgetTree->ForEachWidget(
				[Status, &CheckFontSize](UWidget* Child)
				{
					if (IsInside(Child, Status))
					{
						CheckFontSize(Child);
					}
				});
			TargetCard->WidgetTree->ForEachWidget(CheckFontSize);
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
