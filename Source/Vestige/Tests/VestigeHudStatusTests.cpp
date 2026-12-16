// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/WidgetAnimation.h"
#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeZoneData.h"
#include "CQTest.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformTime.h"
#include "UObject/UnrealType.h"
#include "UI/VestigeHudWidget.h"

namespace VestigeHudStatusTests
{
	TEST_CLASS(HudStatus, "Vestige")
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
			SlateWidget = Hud->TakeWidget();
		}

		TEST_METHOD(StaminaWarningAndExhaustionAreIndependent)
		{
			const UProgressBar* Meter = Cast<UProgressBar>(Hud->GetWidgetFromName(TEXT("StaminaMeter")));
			const UTextBlock* Warning = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("StaminaWarningText")));
			const UTextBlock* Exhausted = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("ExhaustedText")));
			const UImage* Lens = Cast<UImage>(Hud->GetWidgetFromName(TEXT("StaminaLens")));
			const UImage* Light = Cast<UImage>(Hud->GetWidgetFromName(TEXT("StaminaLight")));
			ASSERT_THAT(IsNotNull(Meter));
			ASSERT_THAT(IsNotNull(Warning));
			ASSERT_THAT(IsNotNull(Exhausted));
			ASSERT_THAT(IsNotNull(Lens));
			ASSERT_THAT(IsNotNull(Light));
			ASSERT_THAT(IsTrue(Lens->GetVisibility() == ESlateVisibility::HitTestInvisible));

			Hud->SetStamina(FText::FromString(TEXT("Stamina 50 / 100")), 50, 100, false, false);
			ASSERT_THAT(IsNear(Meter->GetPercent(), 0.5f, 0.001f));
			ASSERT_THAT(IsTrue(Warning->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(Exhausted->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(Lens->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(IsTrue(Light->GetVisibility() == ESlateVisibility::Collapsed));

			Hud->SetStamina(FText::FromString(TEXT("Stamina 50 / 100")), 50, 100, false, true);
			ASSERT_THAT(IsTrue(Warning->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(Exhausted->GetVisibility() != ESlateVisibility::Collapsed));

			Hud->SetStamina(FText::FromString(TEXT("Stamina 0 / 100")), 0, 100, true, true);
			ASSERT_THAT(IsNear(Meter->GetPercent(), 0.f, 0.001f));
			ASSERT_THAT(IsTrue(Warning->GetVisibility() != ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(Light->GetVisibility() != ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(Lens->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(IsTrue(Exhausted->GetVisibility() != ESlateVisibility::Collapsed));

			Hud->SetStamina(FText::FromString(TEXT("Stamina 0 / 100")), 0, 100, true, false);
			ASSERT_THAT(IsTrue(Warning->GetVisibility() != ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(Exhausted->GetVisibility() == ESlateVisibility::Collapsed));

			// The tag owns the warning even when the displayed number is zero.
			Hud->SetStamina(FText::FromString(TEXT("Stamina 0 / 100")), 0, 100, false, false);
			ASSERT_THAT(IsTrue(Warning->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsNear(Meter->GetPercent(), 0.f, 0.001f));
			ASSERT_THAT(IsTrue(Lens->GetVisibility() == ESlateVisibility::HitTestInvisible));
		}

		TEST_METHOD(ZeroStaminaPulsesOnlyOnEntry)
		{
			const FObjectProperty* PulseProperty = FindFProperty<FObjectProperty>(UVestigeHudWidget::StaticClass(), TEXT("StaminaPulse"));
			ASSERT_THAT(IsNotNull(PulseProperty));
			UWidgetAnimation* Pulse = Cast<UWidgetAnimation>(PulseProperty->GetObjectPropertyValue_InContainer(Hud));
			ASSERT_THAT(IsNotNull(Pulse));
			const int32 Start = Hud->GetStaminaPulseStartsForTests();
			Hud->SetStamina(FText::GetEmpty(), 0, 100, true, false);
			ASSERT_THAT(AreEqual(Hud->GetStaminaPulseStartsForTests(), Start + 1));
			Hud->SetStamina(FText::GetEmpty(), 0, 100, true, true);
			ASSERT_THAT(AreEqual(Hud->GetStaminaPulseStartsForTests(), Start + 1));
			Hud->SetStamina(FText::GetEmpty(), 1, 100, false, true);
			ASSERT_THAT(AreEqual(Hud->GetStaminaPulseStartsForTests(), Start + 1));
			Hud->SetStamina(FText::GetEmpty(), 0, 100, true, false);
			ASSERT_THAT(AreEqual(Hud->GetStaminaPulseStartsForTests(), Start + 2));
		}

		TEST_METHOD(TileWaterAndContaminationAreSeparateAndClearTogether)
		{
			const UTextBlock* Water = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("WaterText")));
			const UTextBlock* Contamination = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("TileText")));
			ASSERT_THAT(IsNotNull(Water));
			ASSERT_THAT(IsNotNull(Contamination));

			Hud->SetTileStatus(0, 0);
			const FText Dry = Water->GetText();
			const FText Clean = Contamination->GetText();
			ASSERT_THAT(IsFalse(Dry.IsEmpty()));
			ASSERT_THAT(IsFalse(Clean.IsEmpty()));
			Hud->SetTileStatus(1, 0);
			const FText Wet = Water->GetText();
			ASSERT_THAT(IsFalse(Wet.EqualTo(Dry)));
			ASSERT_THAT(IsTrue(Contamination->GetText().EqualTo(Clean)));
			Hud->SetTileStatus(1, 1);
			const FText Light = Contamination->GetText();
			ASSERT_THAT(IsFalse(Light.EqualTo(Clean)));
			ASSERT_THAT(IsTrue(Water->GetText().EqualTo(Wet)));
			Hud->SetTileStatus(2, 2);
			ASSERT_THAT(IsFalse(Water->GetText().EqualTo(Wet)));
			ASSERT_THAT(IsFalse(Contamination->GetText().EqualTo(Light)));
			const FText SecondWaterLevel = Water->GetText();
			Hud->SetTileStatus(7, 2);
			ASSERT_THAT(IsFalse(Water->GetText().EqualTo(SecondWaterLevel)));
			ASSERT_THAT(IsTrue(Contamination->GetText().EqualTo(UVestigeHudWidget::FormatContamination(2))));
			Hud->ClearTileStatus();
			ASSERT_THAT(IsTrue(Water->GetText().IsEmpty()));
			ASSERT_THAT(IsTrue(Contamination->GetText().IsEmpty()));
		}

		TEST_METHOD(VignetteReplacementAndDestructionDiscardOldLoads)
		{
			Spawner.InitializeGameSubsystems();
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			TArray<const UVestigeContentData*> Definitions;
			Catalog->FindAll(UVestigeZoneData::AssetType, Definitions);
			ASSERT_THAT(IsFalse(Definitions.IsEmpty()));
			const UVestigeZoneData* Zone = Cast<UVestigeZoneData>(Definitions[0]);
			ASSERT_THAT(IsNotNull(Zone));
			const FSoftObjectPath OriginalPath = Zone->GetLevelVignette().ToSoftObjectPath();
			const FSoftObjectPath ReplacementPath = Zone->GetPanorama().ToSoftObjectPath();
			ASSERT_THAT(IsTrue(OriginalPath.IsValid() && ReplacementPath.IsValid() && OriginalPath != ReplacementPath));

			// Use a transient copy to exercise a second real texture without changing the shipped asset.
			UVestigeZoneData* Replacement = DuplicateObject<UVestigeZoneData>(Zone, GetTransientPackage());
			ASSERT_THAT(IsNotNull(Replacement));
			const FSoftObjectProperty* Property =
				FindFProperty<FSoftObjectProperty>(UVestigeZoneData::StaticClass(), TEXT("LevelVignette"));
			ASSERT_THAT(IsNotNull(Property));
			Property->SetPropertyValue_InContainer(Replacement, FSoftObjectPtr(ReplacementPath));
			const UImage* Vignette = Cast<UImage>(Hud->GetWidgetFromName(TEXT("ZoneVignette")));
			ASSERT_THAT(IsNotNull(Vignette));
			Hud->SetStatusZone(Zone);
			Hud->SetStatusZone(Replacement);
			ASSERT_THAT(IsTrue(Hud->GetVignettePathForTests() == ReplacementPath));

			TestCommandBuilder
				.Until(
					TEXT("the replacement vignette is displayed"),
					[Vignette, ReplacementPath]()
					{
						return ReplacementPath.ResolveObject()
							&& Vignette->GetBrush().GetResourceObject() == ReplacementPath.ResolveObject();
					},
					FTimespan::FromSeconds(15.0))
				.Then(
					[this, Vignette, Zone]()
					{
						ASSERT_THAT(IsTrue(Vignette->GetVisibility() == ESlateVisibility::HitTestInvisible));
						Hud->SetStatusZone(nullptr);
						ASSERT_THAT(IsTrue(Hud->GetVignettePathForTests().IsNull()));
						ASSERT_THAT(IsNull(Vignette->GetBrush().GetResourceObject()));
						// Reopen a load, then release the Slate widget before its completion callback.
						Hud->SetStatusZone(Zone);
						SlateWidget.Reset();
						ASSERT_THAT(IsNull(Vignette->GetBrush().GetResourceObject()));
					});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
