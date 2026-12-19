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
			ASSERT_THAT(IsTrue(Light->GetVisibility() == ESlateVisibility::HitTestInvisible));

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

		TEST_METHOD(TheStaminaMeterFollowsFullHalfAndZero)
		{
			const UProgressBar* Meter = Cast<UProgressBar>(Hud->GetWidgetFromName(TEXT("StaminaMeter")));
			ASSERT_THAT(IsNotNull(Meter));
			Hud->SetStamina(FText::GetEmpty(), 100, 100, false, false);
			ASSERT_THAT(IsNear(Meter->GetPercent(), 1.f, 0.001f));
			Hud->SetStamina(FText::GetEmpty(), 50, 100, false, false);
			ASSERT_THAT(IsNear(Meter->GetPercent(), 0.5f, 0.001f));
			Hud->SetStamina(FText::GetEmpty(), 0, 100, true, false);
			ASSERT_THAT(IsNear(Meter->GetPercent(), 0.f, 0.001f));
			// A stamina above its maximum never overfills the meter, and no maximum shows it empty.
			Hud->SetStamina(FText::GetEmpty(), 120, 100, false, false);
			ASSERT_THAT(IsNear(Meter->GetPercent(), 1.f, 0.001f));
			Hud->SetStamina(FText::GetEmpty(), 5, 0, false, false);
			ASSERT_THAT(IsNear(Meter->GetPercent(), 0.f, 0.001f));
		}

		TEST_METHOD(TheLampPulsesOnlyWhileStaminaIsZero)
		{
			const FObjectProperty* PulseProperty = FindFProperty<FObjectProperty>(UVestigeHudWidget::StaticClass(), TEXT("StaminaPulse"));
			ASSERT_THAT(IsNotNull(PulseProperty));
			UWidgetAnimation* Pulse = Cast<UWidgetAnimation>(PulseProperty->GetObjectPropertyValue_InContainer(Hud));
			ASSERT_THAT(IsNotNull(Pulse));
			UImage* Light = Cast<UImage>(Hud->GetWidgetFromName(TEXT("StaminaLight")));
			ASSERT_THAT(IsNotNull(Light));
			Hud->SetStamina(FText::GetEmpty(), 1, 100, false, false);
			ASSERT_THAT(IsFalse(Hud->IsStaminaPulsingForTests()));
			ASSERT_THAT(IsTrue(Light->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(IsNear(Light->GetRenderOpacity(), 1.f, 0.001f));

			const int32 Start = Hud->GetStaminaPulseStartsForTests();
			Hud->SetStamina(FText::GetEmpty(), 0, 100, true, false);
			ASSERT_THAT(AreEqual(Hud->GetStaminaPulseStartsForTests(), Start + 1));
			ASSERT_THAT(IsTrue(Hud->IsStaminaPulsingForTests()));
			// Another update at zero doesn't restart the loop.
			Hud->SetStamina(FText::GetEmpty(), 0, 100, true, true);
			ASSERT_THAT(AreEqual(Hud->GetStaminaPulseStartsForTests(), Start + 1));
			ASSERT_THAT(IsTrue(Hud->IsStaminaPulsingForTests()));

			// Stamina returns while the lamp is dim: it stops pulsing and is fully lit at once.
			Light->SetRenderOpacity(0.1f);
			Hud->SetStamina(FText::GetEmpty(), 1, 100, false, true);
			ASSERT_THAT(AreEqual(Hud->GetStaminaPulseStartsForTests(), Start + 1));
			ASSERT_THAT(IsFalse(Hud->IsStaminaPulsingForTests()));
			ASSERT_THAT(IsTrue(Light->GetVisibility() == ESlateVisibility::HitTestInvisible));
			ASSERT_THAT(IsNear(Light->GetRenderOpacity(), 1.f, 0.001f));

			Hud->SetStamina(FText::GetEmpty(), 0, 100, true, false);
			ASSERT_THAT(AreEqual(Hud->GetStaminaPulseStartsForTests(), Start + 2));
		}

		TEST_METHOD(AHudBuiltAtZeroStaminaPulses)
		{
			UVestigeHudWidget* Fresh = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), Hud->GetClass());
			ASSERT_THAT(IsNotNull(Fresh));
			const UImage* Light = Cast<UImage>(Fresh->GetWidgetFromName(TEXT("StaminaLight")));
			ASSERT_THAT(IsNotNull(Light));
			ASSERT_THAT(IsTrue(Light->GetVisibility() == ESlateVisibility::HitTestInvisible));

			// The HUD can be given its stamina before its Slate widget exists.
			Fresh->SetStamina(FText::GetEmpty(), 0, 100, true, false);
			ASSERT_THAT(IsFalse(Fresh->IsStaminaPulsingForTests()));
			TSharedPtr<SWidget> FreshSlate = Fresh->TakeWidget();
			ASSERT_THAT(IsTrue(Fresh->IsStaminaPulsingForTests()));

			// Rebuilding the Slate widget stops the pulse and starts it again, though no stamina update follows.
			FreshSlate.Reset();
			ASSERT_THAT(IsFalse(Fresh->IsStaminaPulsingForTests()));
			ASSERT_THAT(IsNear(Light->GetRenderOpacity(), 1.f, 0.001f));
			FreshSlate = Fresh->TakeWidget();
			ASSERT_THAT(IsTrue(Fresh->IsStaminaPulsingForTests()));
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
