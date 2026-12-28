// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/VestigeTuneData.h"
#include "Audio/VestigeTuneSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Engine/UserInterfaceSettings.h"
#include "Engine/World.h"
#include "Sound/SoundWave.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeTuneNameWidget.h"
#include "UObject/UnrealType.h"

namespace VestigeTuneNameTests
{
	const TCHAR* const NameWidgetPath = TEXT("/Game/Vestige/UI/WBP_TuneName.WBP_TuneName_C");
	const TCHAR* const HudWidgetPath = TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C");

	TEST_CLASS(TuneName, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeTuneNameWidget* Widget = nullptr;
		TSharedPtr<SWidget> SlateWidget;
		int32 MusicPercent = 0;
		int32 MasterPercent = 0;

		BEFORE_EACH()
		{
			// The developer's own volumes must not decide the tests; they are put back after each.
			UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
			ASSERT_THAT(IsNotNull(Settings));
			MusicPercent = Settings->GetVolumePercent(EVestigeVolumeCategory::Music);
			MasterPercent = Settings->GetVolumePercent(EVestigeVolumeCategory::Master);
			SetVolumes(VestigeVolume::MaxPercent, VestigeVolume::MaxPercent);
			Spawner.InitializeGameSubsystems();
		}

		AFTER_EACH()
		{
			SlateWidget.Reset();
			SetVolumes(MusicPercent, MasterPercent);
		}

		static void SetVolumes(int32 Music, int32 Master)
		{
			UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
			Settings->SetVolumePercent(EVestigeVolumeCategory::Music, Music);
			Settings->SetVolumePercent(EVestigeVolumeCategory::Master, Master);
		}

		UVestigeTuneSubsystem& Tunes()
		{
			UVestigeTuneSubsystem* Subsystem = UVestigeTuneSubsystem::Get(&Spawner.GetWorld());
			check(Subsystem);
			return *Subsystem;
		}

		/** A WBP_TuneName with its Slate widget built, so it has constructed and listens. */
		bool MakeWidget()
		{
			UClass* WidgetClass = LoadClass<UVestigeTuneNameWidget>(nullptr, NameWidgetPath);
			Widget = WidgetClass ? CreateWidget<UVestigeTuneNameWidget>(&Spawner.GetWorld(), WidgetClass) : nullptr;
			if (Widget)
			{
				SlateWidget = Widget->TakeWidget();
			}
			return Widget != nullptr;
		}

		UVestigeTuneData* MakeTune(const TCHAR* Name)
		{
			UVestigeTuneData* Tune = NewObject<UVestigeTuneData>();
			Tune->SetForTests(FText::AsCultureInvariant(Name), {NewObject<USoundWave>(Tune)});
			return Tune;
		}

		float Style(const TCHAR* Property) const
		{
			const FFloatProperty* Found = FindFProperty<FFloatProperty>(UVestigeTuneNameWidget::StaticClass(), Property);
			check(Found);
			return Found->GetPropertyValue_InContainer(Widget);
		}

		float Delay() const { return Style(TEXT("ShowDelaySeconds")); }
		float FadeIn() const { return Style(TEXT("FadeInSeconds")); }
		float Hold() const { return Style(TEXT("HoldSeconds")); }
		float FadeOut() const { return Style(TEXT("FadeOutSeconds")); }

		void TickTimers(float Seconds)
		{
			++GFrameCounter;
			Spawner.GetWorld().GetTimerManager().Tick(0.f);
			++GFrameCounter;
			Spawner.GetWorld().GetTimerManager().Tick(Seconds);
		}

		void WaitOutTheDelay() { TickTimers(Delay() + 0.05f); }

		/** The name's opacity as the widget's tick would set it Age seconds after the name appeared. */
		void UpdateAt(double Age) { Widget->UpdateOpacity(Spawner.GetWorld().GetTimeSeconds() + Age); }

		bool IsShowing() const { return Widget->GetVisibility() == ESlateVisibility::HitTestInvisible; }
		bool IsCollapsed() const { return Widget->GetVisibility() == ESlateVisibility::Collapsed; }

		FString ShownText() const
		{
			const UTextBlock* Text = Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("NameText")));
			return Text ? Text->GetText().ToString() : FString(TEXT("<missing>"));
		}

		/** Reports Tune and lets its name's time come. */
		void Start(const UVestigeTuneData& Tune)
		{
			Tunes().ReportStarted(Tune);
			WaitOutTheDelay();
		}

		/** Whether Tune's name shows when it starts again. */
		bool ShowsAgain(const UVestigeTuneData& Tune)
		{
			Start(Tune);
			return IsShowing();
		}

		TEST_METHOD(TheNameWaitsTwoSecondsThenFades)
		{
			ASSERT_THAT(IsTrue(MakeWidget()));
			ASSERT_THAT(IsNear(2.f, Delay(), 0.001f, TEXT("MusicDesign.md: the name fades in about two seconds after the tune")));
			const UVestigeTuneData* Tune = MakeTune(TEXT("Done by Hand"));
			ASSERT_THAT(IsTrue(IsCollapsed()));

			Tunes().ReportStarted(*Tune);
			TickTimers(Delay() - 0.1f);
			ASSERT_THAT(IsTrue(IsCollapsed()));
			TickTimers(0.2f);
			ASSERT_THAT(IsTrue(IsShowing()));
			ASSERT_THAT(AreEqual(FString(TEXT("Done by Hand")), ShownText()));
			ASSERT_THAT(IsNear(0.f, Widget->GetRenderOpacity(), 0.001f));

			UpdateAt(FadeIn() / 2.f);
			ASSERT_THAT(IsTrue(Widget->GetRenderOpacity() > 0.f && Widget->GetRenderOpacity() < 1.f));
			UpdateAt(FadeIn() + Hold() / 2.f);
			ASSERT_THAT(IsNear(1.f, Widget->GetRenderOpacity(), 0.001f));
			UpdateAt(FadeIn() + Hold() + FadeOut() / 2.f);
			ASSERT_THAT(IsTrue(Widget->GetRenderOpacity() > 0.f && Widget->GetRenderOpacity() < 1.f));
			ASSERT_THAT(IsTrue(IsShowing()));
			UpdateAt(FadeIn() + Hold() + FadeOut() + 0.01f);
			ASSERT_THAT(IsTrue(IsCollapsed()));
		}

		TEST_METHOD(ATuneShowsItsNameOnce)
		{
			ASSERT_THAT(IsTrue(MakeWidget()));
			const UVestigeTuneData* Tune = MakeTune(TEXT("The Quiet Cup"));
			Start(*Tune);
			ASSERT_THAT(IsTrue(IsShowing()));
			UpdateAt(FadeIn() + Hold() + FadeOut() + 0.01f);

			ASSERT_THAT(IsFalse(ShowsAgain(*Tune)));
			// Another tune still shows its own.
			ASSERT_THAT(IsTrue(ShowsAgain(*MakeTune(TEXT("Boots by the Door")))));
		}

		TEST_METHOD(ANewFarmInTheSameSittingDoesNotShowItAgain)
		{
			ASSERT_THAT(IsTrue(MakeWidget()));
			const UVestigeTuneData* Tune = MakeTune(TEXT("A Pocket of Seeds"));
			Start(*Tune);
			UpdateAt(FadeIn());

			// Leaving the farm takes its HUD along; the next farm makes a new one in the same game.
			const UVestigeTuneNameWidget* Old = Widget;
			SlateWidget.Reset();
			ASSERT_THAT(IsFalse(Tunes().OnTuneStarted.IsBoundToObject(Old)));
			ASSERT_THAT(IsTrue(MakeWidget()));
			ASSERT_THAT(IsFalse(ShowsAgain(*Tune)));
		}

		TEST_METHOD(LeavingWhileANameWaitsShowsNothing)
		{
			ASSERT_THAT(IsTrue(MakeWidget()));
			const UVestigeTuneData* Tune = MakeTune(TEXT("Done by Hand"));
			Tunes().ReportStarted(*Tune);
			SlateWidget.Reset();
			WaitOutTheDelay();
			ASSERT_THAT(IsTrue(IsCollapsed()));
			ASSERT_THAT(IsFalse(Tunes().WasNameShown(*Tune)));
		}

		TEST_METHOD(AnOpenScreenSkipsTheNameAndItShowsNextTime)
		{
			ASSERT_THAT(IsTrue(MakeWidget()));
			const UVestigeTuneData* Tune = MakeTune(TEXT("Hat on the Fencepost"));
			Widget->SetScreenOpen(true);
			Start(*Tune);
			ASSERT_THAT(IsTrue(IsCollapsed()));
			Widget->SetScreenOpen(false);
			ASSERT_THAT(IsTrue(ShowsAgain(*Tune)));

			// A screen opened and closed again before the name's time doesn't stop it.
			const UVestigeTuneData* Other = MakeTune(TEXT("Apron on Its Hook"));
			Tunes().ReportStarted(*Other);
			Widget->SetScreenOpen(true);
			Widget->SetScreenOpen(false);
			WaitOutTheDelay();
			ASSERT_THAT(IsTrue(IsShowing()));
		}

		TEST_METHOD(AScreenDuringTheFadeInLetsItShowAgain)
		{
			ASSERT_THAT(IsTrue(MakeWidget()));
			const UVestigeTuneData* Tune = MakeTune(TEXT("How Tall We Were"));
			Start(*Tune);
			UpdateAt(FadeIn() / 2.f);
			Widget->SetScreenOpen(true);
			ASSERT_THAT(IsTrue(IsCollapsed()));
			Widget->SetScreenOpen(false);
			ASSERT_THAT(IsTrue(ShowsAgain(*Tune)));
		}

		TEST_METHOD(ANameFullyShownCountsEvenIfAScreenHidesIt)
		{
			ASSERT_THAT(IsTrue(MakeWidget()));
			const UVestigeTuneData* Tune = MakeTune(TEXT("How Tall We Were"));
			Start(*Tune);
			UpdateAt(FadeIn());
			Widget->SetScreenOpen(true);
			ASSERT_THAT(IsTrue(IsCollapsed()));
			Widget->SetScreenOpen(false);
			ASSERT_THAT(IsFalse(ShowsAgain(*Tune)));
		}

		TEST_METHOD(ATuneThatIsGoneShowsNothing)
		{
			ASSERT_THAT(IsTrue(MakeWidget()));
			UVestigeTuneData* Tune = MakeTune(TEXT("Done by Hand"));
			Tunes().ReportStarted(*Tune);
			Tune->MarkAsGarbage();
			WaitOutTheDelay();
			ASSERT_THAT(IsTrue(IsCollapsed()));
		}

		TEST_METHOD(MutedMusicShowsNoName)
		{
			ASSERT_THAT(IsTrue(MakeWidget()));
			const UVestigeTuneData* Tune = MakeTune(TEXT("Boots by the Door"));
			SetVolumes(VestigeVolume::MinPercent, VestigeVolume::MaxPercent);
			ASSERT_THAT(IsFalse(ShowsAgain(*Tune), TEXT("Music at 0")));
			SetVolumes(VestigeVolume::MaxPercent, VestigeVolume::MinPercent);
			ASSERT_THAT(IsFalse(ShowsAgain(*Tune), TEXT("Master at 0")));
			SetVolumes(VestigeVolume::MaxPercent, VestigeVolume::MaxPercent);
			ASSERT_THAT(IsTrue(ShowsAgain(*Tune), TEXT("skipped names were not counted as shown")));
		}

		TEST_METHOD(TheNextTuneReplacesAWaitingName)
		{
			ASSERT_THAT(IsTrue(MakeWidget()));
			Tunes().ReportStarted(*MakeTune(TEXT("First")));
			TickTimers(Delay() / 2.f);
			const UVestigeTuneData* Second = MakeTune(TEXT("Second"));
			Tunes().ReportStarted(*Second);
			// Past the first's time, not yet the second's.
			TickTimers(Delay() * 0.75f);
			ASSERT_THAT(IsTrue(IsCollapsed()));
			TickTimers(Delay() * 0.5f);
			ASSERT_THAT(IsTrue(IsShowing()));
			ASSERT_THAT(AreEqual(FString(TEXT("Second")), ShownText()));
		}

		/** WBP_Hud with its Slate widget built, and the parts of it under test. */
		UVestigeHudWidget* MakeHud()
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, HudWidgetPath);
			UVestigeHudWidget* Hud = HudClass ? CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass) : nullptr;
			if (Hud)
			{
				SlateWidget = Hud->TakeWidget();
			}
			return Hud;
		}

		TEST_METHOD(TheHudHasTheTuneName)
		{
			UVestigeHudWidget* Hud = MakeHud();
			ASSERT_THAT(IsNotNull(Hud));
			const USizeBox* Box = Cast<USizeBox>(Hud->GetWidgetFromName(TEXT("TuneNameSize")));
			Widget = Cast<UVestigeTuneNameWidget>(Hud->GetWidgetFromName(TEXT("TuneName")));
			ASSERT_THAT(IsTrue(Box && Widget));
			ASSERT_THAT(IsTrue(Widget->GetParent() == Box));

			// Each thing that takes the screen over hides the name, so it can show at a later start.
			struct FHolder
			{
				const TCHAR* Name;
				void (UVestigeHudWidget::*SetOpen)(bool);
			};
			const FHolder Holders[] = {{TEXT("talk"), &UVestigeHudWidget::SetTalking}, {TEXT("bag"), &UVestigeHudWidget::SetBagOpen},
				{TEXT("settings"), &UVestigeHudWidget::SetSettingsOpen}, {TEXT("pause menu"), &UVestigeHudWidget::SetPauseMenuOpen}};
			const UVestigeTuneData* Tune = MakeTune(TEXT("Done by Hand"));
			for (const FHolder& Holder : Holders)
			{
				(Hud->*Holder.SetOpen)(true);
				ASSERT_THAT(IsFalse(ShowsAgain(*Tune), Holder.Name));
				(Hud->*Holder.SetOpen)(false);
			}
			ASSERT_THAT(IsTrue(ShowsAgain(*Tune)));
		}

		TEST_METHOD(EveryNameFitsItsBox)
		{
			const UVestigeHudWidget* Hud = MakeHud();
			ASSERT_THAT(IsNotNull(Hud));
			const USizeBox* Box = Cast<USizeBox>(Hud->GetWidgetFromName(TEXT("TuneNameSize")));
			ASSERT_THAT(IsNotNull(Box));
			ASSERT_THAT(IsTrue(MakeWidget()));
			UTextBlock* Text = Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("NameText")));
			ASSERT_THAT(IsNotNull(Text));
			Widget->SetVisibility(ESlateVisibility::HitTestInvisible);

			for (const TCHAR* Suffix :
				{TEXT("Morning1"), TEXT("Morning2"), TEXT("Morning3"), TEXT("Day1"), TEXT("Day2"), TEXT("Evening1"), TEXT("Evening2")})
			{
				const FString Path = FString::Printf(TEXT("/Game/Vestige/Audio/Music/DA_Tune_%s.DA_Tune_%s"), Suffix, Suffix);
				const UVestigeTuneData* Tune = LoadObject<UVestigeTuneData>(nullptr, *Path);
				ASSERT_THAT(IsNotNull(Tune, Suffix));
				Text->SetText(Tune->GetTuneName());
				SlateWidget->MarkPrepassAsDirty();
				SlateWidget->SlatePrepass(1.f);
				const double Width = SlateWidget->GetDesiredSize().X;
				ASSERT_THAT(IsTrue(Width > 0.0 && Width <= Box->GetWidthOverride(),
					*FString::Printf(TEXT("%s is %.0f wide in a box of %.0f"), Suffix, Width, Box->GetWidthOverride())));
			}
		}

		/** The HUD's own tune name, in a HUD laid out for a window of PixelSize at Percent interface scale. */
		UVestigeHudWidget* MakeHudAtScale(const FIntPoint& PixelSize, int32 Percent, FVector2D& OutLayoutSize)
		{
			UVestigeHudWidget* Hud = MakeHud();
			Widget = Hud ? Cast<UVestigeTuneNameWidget>(Hud->GetWidgetFromName(TEXT("TuneName"))) : nullptr;
			if (!Widget)
			{
				return nullptr;
			}
			const float Scale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(PixelSize) * Percent / 100.f;
			OutLayoutSize = FVector2D(PixelSize) / Scale;
			Hud->UpdateCardLayoutForTests(OutLayoutSize);
			return Hud;
		}

		/** The prompt area with the HUD measured as a painted frame would have left it. */
		FBox2D PromptArea(const UVestigeHudWidget& Hud, const FVector2D& LayoutSize)
		{
			SlateWidget->MarkPrepassAsDirty();
			SlateWidget->SlatePrepass(1.f);
			return Hud.GetPromptArea(LayoutSize);
		}

		static float CompassBottom(const UVestigeHudWidget& Hud)
		{
			const UWidget* Compass = Hud.GetWidgetFromName(TEXT("Compass"));
			const UCanvasPanelSlot* Slot = Compass ? Cast<UCanvasPanelSlot>(Compass->Slot) : nullptr;
			return Slot ? Slot->GetPosition().Y + Slot->GetSize().Y : 0.f;
		}

		TEST_METHOD(ThePromptAreaStartsBelowANameUnderTheCompass)
		{
			FVector2D LayoutSize;
			UVestigeHudWidget* Hud = MakeHudAtScale(FIntPoint(1280, 800), 150, LayoutSize);
			ASSERT_THAT(IsNotNull(Hud));
			const float Compass = CompassBottom(*Hud);
			ASSERT_THAT(IsTrue(Compass > 0.f));
			ASSERT_THAT(IsNear(Compass, static_cast<float>(PromptArea(*Hud, LayoutSize).Min.Y), 0.01f, TEXT("before the name")));

			Start(*MakeTune(TEXT("Hat on the Fencepost")));
			ASSERT_THAT(IsTrue(IsShowing()));
			UpdateAt(FadeIn());
			const FBox2D During = PromptArea(*Hud, LayoutSize);
			const USizeBox* Box = Cast<USizeBox>(Hud->GetWidgetFromName(TEXT("TuneNameSize")));
			const UCanvasPanelSlot* NameSlot = Box ? Cast<UCanvasPanelSlot>(Box->Slot) : nullptr;
			ASSERT_THAT(IsNotNull(NameSlot));
			const double NameHeight = Widget->GetDesiredSize().Y;
			ASSERT_THAT(IsTrue(NameHeight > 0.0));
			ASSERT_THAT(IsTrue(During.Min.Y >= NameSlot->GetPosition().Y + NameHeight - 0.01, TEXT("the area reaches the name")));
			ASSERT_THAT(IsTrue(During.GetSize().Y > 0.0));

			UpdateAt(FadeIn() + Hold() + FadeOut() + 0.01f);
			ASSERT_THAT(IsNear(Compass, static_cast<float>(PromptArea(*Hud, LayoutSize).Min.Y), 0.01f, TEXT("after the name")));
		}

		TEST_METHOD(ANameBesideTheCompassLeavesThePromptArea)
		{
			FVector2D LayoutSize;
			UVestigeHudWidget* Hud = MakeHudAtScale(FIntPoint(1920, 1080), 100, LayoutSize);
			ASSERT_THAT(IsNotNull(Hud));
			const FBox2D Before = PromptArea(*Hud, LayoutSize);
			Start(*MakeTune(TEXT("Hat on the Fencepost")));
			ASSERT_THAT(IsTrue(IsShowing()));
			UpdateAt(FadeIn());
			const FBox2D During = PromptArea(*Hud, LayoutSize);
			ASSERT_THAT(IsTrue(During.Min.Equals(Before.Min, 0.01) && During.Max.Equals(Before.Max, 0.01)));
		}

		TEST_METHOD(TheNameMovesUnderTheCompassAtALargeScale)
		{
			UVestigeHudWidget* Hud = MakeHud();
			ASSERT_THAT(IsNotNull(Hud));
			const USizeBox* Box = Cast<USizeBox>(Hud->GetWidgetFromName(TEXT("TuneNameSize")));
			const UWidget* Compass = Hud->GetWidgetFromName(TEXT("Compass"));
			ASSERT_THAT(IsTrue(Box && Compass));
			const UCanvasPanelSlot* NameSlot = Cast<UCanvasPanelSlot>(Box->Slot);
			const UCanvasPanelSlot* CompassSlot = Cast<UCanvasPanelSlot>(Compass->Slot);
			ASSERT_THAT(IsTrue(NameSlot && CompassSlot));
			const float AuthoredY = NameSlot->GetPosition().Y;
			const float CompassBottom = CompassSlot->GetPosition().Y + CompassSlot->GetSize().Y;

			const auto LayOut = [Hud](const FIntPoint& PixelSize, int32 Percent)
			{
				const float Scale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(PixelSize) * Percent / 100.f;
				Hud->UpdateCardLayoutForTests(FVector2D(PixelSize) / Scale);
			};
			LayOut(FIntPoint(1920, 1080), 100);
			ASSERT_THAT(IsNear(AuthoredY, static_cast<float>(NameSlot->GetPosition().Y), 0.01f));
			LayOut(FIntPoint(1280, 800), 150);
			ASSERT_THAT(IsTrue(NameSlot->GetPosition().Y >= CompassBottom));
			LayOut(FIntPoint(1920, 1080), 100);
			ASSERT_THAT(IsNear(AuthoredY, static_cast<float>(NameSlot->GetPosition().Y), 0.01f));
		}
	};
}

#endif
