// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ActorTestSpawner.h"
#include "Components/TextBlock.h"
#include "Core/VestigeSaveRecord.h"
#include "CQTest.h"
#include "Engine/World.h"
#include "Inventory/VestigeWalletComponent.h"
#include "Inventory/VestigeWalletSaveData.h"
#include "Sound/SoundBase.h"
#include "Tests/VestigeTestMoneyWidget.h"
#include "TimerManager.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeMoneyWidget.h"
#include "UObject/UnrealType.h"

// The money line and its payout count (Systems/06-UserInterface.md, "The money line and the payout count"). The behavior runs on a
// test subclass with the text block WBP_Money binds, and the test drives the count with chosen times: a test world's timers don't
// run on their own. The asset tests load WBP_Money and WBP_Hud as the game does.

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeMoneyLineTests
{
	const TCHAR* const HudWidgetPath = TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C");
	const TCHAR* const MoneyWidgetPath = TEXT("/Game/Vestige/UI/WBP_Money.WBP_Money_C");

	/** A step past the end of a count that started at world time 0 with the default timing (0.5 s delay, 1.2 s count). */
	constexpr double AfterTheEnd = 0.5 + 1.2 + 0.01;

	TEST_CLASS(MoneyLine, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeTestMoneyWidget* Line = nullptr;
		UVestigeWalletComponent* Wallet = nullptr;

		/** A line with its text block and a wallet of 100 coins that it follows. */
		BEFORE_EACH()
		{
			Line = CreateWidget<UVestigeTestMoneyWidget>(&Spawner.GetWorld(), UVestigeTestMoneyWidget::StaticClass());
			ASSERT_THAT(IsNotNull(Line));
			Line->MakeParts();
			Wallet = &MakeWallet();
			ASSERT_THAT(IsTrue(Wallet->AddMoney(100)));
			Line->FollowWalletForTests(Wallet);
		}

		/** A wallet of its own, empty, not the player's. */
		UVestigeWalletComponent& MakeWallet()
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			return *NewObject<UVestigeWalletComponent>(&Owner);
		}

		/** The world's time, which the count starts at: a test world's clock stands still. */
		double Now() { return Spawner.GetWorld().GetTimeSeconds(); }

		/** Whether the line shows exactly this many coins. */
		bool Shows(int32 Money) { return Line->GetMoneyTextForTests().ToString() == UVestigeMoneyWidget::FormatMoney(Money).ToString(); }

		/** The total in Low to High that the line shows, found by trying each, or INDEX_NONE when it shows none of them. */
		int32 ShownBetween(int32 Low, int32 High)
		{
			for (int32 Money = Low; Money <= High; ++Money)
			{
				if (Shows(Money))
				{
					return Money;
				}
			}
			return INDEX_NONE;
		}

		TEST_METHOD(TheLineShowsTheMoneyAtOnce)
		{
			ASSERT_THAT(IsTrue(Shows(100)));
			ASSERT_THAT(IsFalse(Line->IsCounting()));

			UVestigeWalletComponent& Other = MakeWallet();
			ASSERT_THAT(IsTrue(Other.AddMoney(250)));
			Line->FollowWalletForTests(&Other);

			ASSERT_THAT(IsTrue(Shows(250)));
		}

		TEST_METHOD(TheLineIsEmptyWithoutAWallet)
		{
			Line->FollowWalletForTests(nullptr);

			ASSERT_THAT(IsTrue(Line->GetMoneyTextForTests().IsEmpty()));
		}

		TEST_METHOD(TheLineFollowsOneWalletAtATime)
		{
			UVestigeWalletComponent& Other = MakeWallet();
			ASSERT_THAT(IsTrue(Other.AddMoney(7)));
			Line->FollowWalletForTests(&Other);

			// The first wallet is let go: a change there leaves the line alone.
			ASSERT_THAT(IsTrue(Wallet->AddMoney(50)));
			ASSERT_THAT(IsTrue(Shows(7)));
			ASSERT_THAT(IsTrue(Other.AddMoney(3)));
			ASSERT_THAT(IsTrue(Shows(10)));
		}

		TEST_METHOD(APayoutCountsUpFromTheOldTotal)
		{
			ASSERT_THAT(IsTrue(Wallet->AddMoney(300, VestigeGameplayTags::Money_Payout_Shipping)));
			const double Start = Now();

			// The wallet holds the new total at once; the line holds the old one, through the delay.
			ASSERT_THAT(AreEqual(Wallet->GetMoney(), 400));
			ASSERT_THAT(IsTrue(Shows(100)));
			ASSERT_THAT(IsTrue(Line->IsCounting()));
			ASSERT_THAT(IsTrue(Line->HasCountTimerForTests()));
			Line->UpdateCount(Start + 0.4);
			ASSERT_THAT(IsTrue(Shows(100)));
			ASSERT_THAT(AreEqual(Line->GetTicksPlayed(), 0));

			Line->UpdateCount(Start + 1.1);
			const int32 Mid = ShownBetween(101, 399);
			ASSERT_THAT(IsTrue(Mid != INDEX_NONE));
			ASSERT_THAT(IsTrue(Line->IsCounting()));

			Line->UpdateCount(Start + AfterTheEnd);
			ASSERT_THAT(IsTrue(Shows(400)));
			ASSERT_THAT(IsFalse(Line->IsCounting()));
		}

		TEST_METHOD(APayoutThatAddsNothingShowsAtOnce)
		{
			TestRunner->AddExpectedMessagePlain(TEXT("passes the limit"), ELogVerbosity::Warning);
			ASSERT_THAT(IsTrue(Wallet->AddMoney(VestigeWallet::MaxMoney)));
			ASSERT_THAT(IsTrue(Shows(VestigeWallet::MaxMoney)));

			TestRunner->AddExpectedMessagePlain(TEXT("passes the limit"), ELogVerbosity::Warning);
			ASSERT_THAT(IsTrue(Wallet->AddMoney(5, VestigeGameplayTags::Money_Payout_Shipping)));

			ASSERT_THAT(IsFalse(Line->IsCounting()));
			ASSERT_THAT(IsTrue(Shows(VestigeWallet::MaxMoney)));
		}

		TEST_METHOD(APurchaseShowsTheNewTotalAtOnce)
		{
			ASSERT_THAT(IsTrue(Wallet->SpendMoney(30)));

			ASSERT_THAT(IsTrue(Shows(70)));
			ASSERT_THAT(IsFalse(Line->IsCounting()));
			ASSERT_THAT(IsFalse(Line->HasCountTimerForTests()));
		}

		TEST_METHOD(AnAddWithNoSourceShowsTheNewTotalAtOnce)
		{
			// Only a payout counts up: a refund or a gift jumps.
			ASSERT_THAT(IsTrue(Wallet->AddMoney(50)));

			ASSERT_THAT(IsTrue(Shows(150)));
			ASSERT_THAT(IsFalse(Line->IsCounting()));
			ASSERT_THAT(AreEqual(Line->GetTicksPlayed(), 0));
		}

		TEST_METHOD(ALoadAndANewGameShowAtOnce)
		{
			FVestigeWalletSaveData Data;
			Data.Money = 640;
			int32 LeftOut = 0;
			ASSERT_THAT(IsTrue(Wallet->ReadSaveRecord(FVestigeSaveRecord::Write(Data), LeftOut)));

			ASSERT_THAT(IsTrue(Shows(640)));
			ASSERT_THAT(IsFalse(Line->IsCounting()));

			Wallet->StartNewGame();

			ASSERT_THAT(IsTrue(Shows(Wallet->GetStartingMoney())));
			ASSERT_THAT(IsFalse(Line->IsCounting()));
		}

		TEST_METHOD(AChangeDuringTheCountShowsTheTrueTotal)
		{
			ASSERT_THAT(IsTrue(Wallet->AddMoney(300, VestigeGameplayTags::Money_Payout_Shipping)));
			Line->UpdateCount(Now() + 1.1);
			ASSERT_THAT(IsTrue(Line->IsCounting()));

			ASSERT_THAT(IsTrue(Wallet->SpendMoney(50)));

			ASSERT_THAT(IsTrue(Shows(350)));
			ASSERT_THAT(IsFalse(Line->IsCounting()));
			ASSERT_THAT(IsFalse(Line->HasCountTimerForTests()));
			// A late step of the ended count changes nothing.
			Line->UpdateCount(Now() + AfterTheEnd);
			ASSERT_THAT(IsTrue(Shows(350)));
		}

		TEST_METHOD(AChangeDuringTheDelayShowsTheTrueTotal)
		{
			ASSERT_THAT(IsTrue(Wallet->AddMoney(300, VestigeGameplayTags::Money_Payout_Shipping)));
			ASSERT_THAT(IsTrue(Shows(100)));

			ASSERT_THAT(IsTrue(Wallet->SpendMoney(20)));

			ASSERT_THAT(IsTrue(Shows(380)));
			ASSERT_THAT(IsFalse(Line->IsCounting()));
			ASSERT_THAT(IsFalse(Line->HasCountTimerForTests()));
		}

		TEST_METHOD(ASecondPayoutCountsFromTheTrueOldTotal)
		{
			ASSERT_THAT(IsTrue(Wallet->AddMoney(300, VestigeGameplayTags::Money_Payout_Shipping)));
			Line->UpdateCount(Now() + 1.0);

			ASSERT_THAT(IsTrue(Wallet->AddMoney(50, VestigeGameplayTags::Money_Payout_Shipping)));

			// The new count starts at the total the wallet held, not at what the line had reached.
			ASSERT_THAT(IsTrue(Shows(400)));
			ASSERT_THAT(IsTrue(Line->IsCounting()));
			Line->UpdateCount(Now() + AfterTheEnd);
			ASSERT_THAT(IsTrue(Shows(450)));
		}

		TEST_METHOD(TheCountStopsWhenDone)
		{
			ASSERT_THAT(IsTrue(Wallet->AddMoney(300, VestigeGameplayTags::Money_Payout_Shipping)));
			Line->UpdateCount(Now() + 1.0);
			ASSERT_THAT(IsTrue(Line->HasCountTimerForTests()));

			Line->UpdateCount(Now() + AfterTheEnd);

			// Nothing is left to run between counts.
			ASSERT_THAT(IsFalse(Line->IsCounting()));
			ASSERT_THAT(IsFalse(Line->HasCountTimerForTests()));
			const int32 Ticks = Line->GetTicksPlayed();
			Line->UpdateCount(Now() + AfterTheEnd + 1.0);
			ASSERT_THAT(AreEqual(Line->GetTicksPlayed(), Ticks));
			ASSERT_THAT(IsTrue(Shows(400)));
		}

		TEST_METHOD(TheCountPlaysTheModelsTicks)
		{
			ASSERT_THAT(IsTrue(Wallet->AddMoney(300, VestigeGameplayTags::Money_Payout_Shipping)));
			const double Start = Now();

			// No tick before the number moves, one when it does, none for the same moment twice.
			Line->UpdateCount(Start + 0.3);
			ASSERT_THAT(AreEqual(Line->GetTicksPlayed(), 0));
			Line->UpdateCount(Start + 1.0);
			ASSERT_THAT(AreEqual(Line->GetTicksPlayed(), 1));
			Line->UpdateCount(Start + 1.0);
			ASSERT_THAT(AreEqual(Line->GetTicksPlayed(), 1));

			// The end always ticks.
			Line->UpdateCount(Start + AfterTheEnd);
			ASSERT_THAT(AreEqual(Line->GetTicksPlayed(), 2));
		}

		TEST_METHOD(DestructStopsTheCount)
		{
			ASSERT_THAT(IsTrue(Wallet->AddMoney(300, VestigeGameplayTags::Money_Payout_Shipping)));
			ASSERT_THAT(IsTrue(Line->HasCountTimerForTests()));

			Line->DestructForTests();

			ASSERT_THAT(IsFalse(Line->IsCounting()));
			ASSERT_THAT(IsFalse(Line->HasCountTimerForTests()));
			// The wallet is let go too: a later change leaves the line as it was.
			ASSERT_THAT(IsTrue(Wallet->AddMoney(10)));
			ASSERT_THAT(IsTrue(Shows(100)));
		}

		TEST_METHOD(TheLineDoesNotTakeTheMouse) { ASSERT_THAT(IsTrue(Line->GetVisibility() == ESlateVisibility::HitTestInvisible)); }

		TEST_METHOD(TheLineShowsCoinsAndTheAmount)
		{
			ASSERT_THAT(AreEqual(UVestigeMoneyWidget::FormatMoney(100).ToString(), FString(TEXT("Coins 100"))));
			ASSERT_THAT(AreEqual(UVestigeMoneyWidget::FormatMoney(0).ToString(), FString(TEXT("Coins 0"))));
			// The number is written as the current culture writes it ("1,500" in English, "1 500" in Swedish), so the test
			// doesn't hard-code a culture.
			ASSERT_THAT(
				AreEqual(UVestigeMoneyWidget::FormatMoney(1500).ToString(), FString(TEXT("Coins ")) + FText::AsNumber(1500).ToString()));
			ASSERT_THAT(AreEqual(
				UVestigeMoneyWidget::FormatMoney(1234567).ToString(), FString(TEXT("Coins ")) + FText::AsNumber(1234567).ToString()));
		}

		// ---- The assets ----

		TEST_METHOD(TheHudHasTheMoneyLine)
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, HudWidgetPath);
			ASSERT_THAT(IsNotNull(HudClass));
			UVestigeHudWidget* Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Hud));
			ASSERT_THAT(IsNotNull(Hud->WidgetTree.Get()));

			TArray<UWidget*> Widgets;
			Hud->WidgetTree->GetAllWidgets(Widgets);
			int32 MoneyLines = 0;
			for (const UWidget* InTree : Widgets)
			{
				MoneyLines += Cast<UVestigeMoneyWidget>(InTree) ? 1 : 0;
			}

			ASSERT_THAT(AreEqual(MoneyLines, 1));
			// The old text block of the HUD itself is gone: the line is the money line's alone.
			ASSERT_THAT(IsNull(Hud->GetWidgetFromName(TEXT("MoneyText"))));
		}

		TEST_METHOD(TheMoneyLineShowsItsTextInItsAsset)
		{
			UClass* MoneyClass = LoadClass<UVestigeMoneyWidget>(nullptr, MoneyWidgetPath);
			ASSERT_THAT(IsNotNull(MoneyClass));
			UVestigeMoneyWidget* AssetLine = CreateWidget<UVestigeMoneyWidget>(&Spawner.GetWorld(), MoneyClass);
			ASSERT_THAT(IsNotNull(AssetLine));
			UWidgetTree* Tree = AssetLine->WidgetTree.Get();
			ASSERT_THAT(IsNotNull(Tree));
			ASSERT_THAT(IsNotNull(Cast<UTextBlock>(Tree->FindWidget(TEXT("MoneyText")))));

			AssetLine->FollowWalletForTests(Wallet);

			ASSERT_THAT(AreEqual(AssetLine->GetMoneyTextForTests().ToString(), UVestigeMoneyWidget::FormatMoney(100).ToString()));
		}

		TEST_METHOD(TheMoneyLineHasATickSound)
		{
			const UClass* MoneyClass = LoadClass<UVestigeMoneyWidget>(nullptr, MoneyWidgetPath);
			ASSERT_THAT(IsNotNull(MoneyClass));
			const FObjectProperty* SoundProperty =
				FindFProperty<FObjectProperty>(UVestigeMoneyWidget::StaticClass(), TEXT("CountTickSound"));
			ASSERT_THAT(IsNotNull(SoundProperty));

			const USoundBase* Sound = Cast<USoundBase>(SoundProperty->GetObjectPropertyValue_InContainer(MoneyClass->GetDefaultObject()));

			ASSERT_THAT(IsNotNull(Sound));
			// A looping tick would never end.
			ASSERT_THAT(IsFalse(Sound->IsLooping()));
		}

		// The line the player hears is the copy WBP_Hud holds, not WBP_Money's class defaults: a sound set only on the defaults
		// leaves the HUD's copy empty and the count silent (2026-11-29).
		TEST_METHOD(TheMoneyLineInTheHudHasATickSound)
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, HudWidgetPath);
			ASSERT_THAT(IsNotNull(HudClass));
			UVestigeHudWidget* Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Hud));
			ASSERT_THAT(IsNotNull(Hud->WidgetTree.Get()));
			TArray<UWidget*> Widgets;
			Hud->WidgetTree->GetAllWidgets(Widgets);
			const UVestigeMoneyWidget* HudLine = nullptr;
			for (const UWidget* InTree : Widgets)
			{
				HudLine = Cast<UVestigeMoneyWidget>(InTree);
				if (HudLine)
				{
					break;
				}
			}
			ASSERT_THAT(IsNotNull(HudLine));
			const UClass* MoneyClass = LoadClass<UVestigeMoneyWidget>(nullptr, MoneyWidgetPath);
			ASSERT_THAT(IsNotNull(MoneyClass));
			const FObjectProperty* SoundProperty =
				FindFProperty<FObjectProperty>(UVestigeMoneyWidget::StaticClass(), TEXT("CountTickSound"));
			ASSERT_THAT(IsNotNull(SoundProperty));

			const USoundBase* Sound = Cast<USoundBase>(SoundProperty->GetObjectPropertyValue_InContainer(HudLine));
			const USoundBase* DefaultSound =
				Cast<USoundBase>(SoundProperty->GetObjectPropertyValue_InContainer(MoneyClass->GetDefaultObject()));

			ASSERT_THAT(IsNotNull(Sound));
			ASSERT_THAT(IsFalse(Sound->IsLooping()));
			// The copy follows WBP_Money: an older sound of its own would pass the checks above while the old tick plays.
			ASSERT_THAT(IsTrue(Sound == DefaultSound));
		}

		TEST_METHOD(TheMoneyLineDoesNotTick)
		{
			const UWidgetBlueprintGeneratedClass* MoneyClass =
				Cast<UWidgetBlueprintGeneratedClass>(LoadClass<UUserWidget>(nullptr, MoneyWidgetPath));
			ASSERT_THAT(IsNotNull(MoneyClass));

			ASSERT_THAT(IsFalse(MoneyClass->ClassRequiresNativeTick()));
		}
	};
}

#endif
