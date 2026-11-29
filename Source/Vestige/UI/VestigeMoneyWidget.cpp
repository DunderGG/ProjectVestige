// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "UI/VestigeMoneyWidget.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Components/TextBlock.h"
#include "Core/VestigeLog.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "VestigeMoneyWidget"

UVestigeMoneyWidget::UVestigeMoneyWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// The money line never takes the mouse. Internal, as the HUD widget's constructor does, so no visibility event fires on the default object.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

FText UVestigeMoneyWidget::FormatMoney(int32 Money)
{
	return FText::FormatNamed(LOCTEXT("Money", "Coins {Money}"), TEXT("Money"), FText::AsNumber(Money));
}

void UVestigeMoneyWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const APlayerState* PlayerState = GetOwningPlayerState();
	FollowWallet(PlayerState ? PlayerState->FindComponentByClass<UVestigeWalletComponent>() : nullptr);
}

void UVestigeMoneyWidget::NativeDestruct()
{
	StopFollowingWallet();
	StopCount();
	Super::NativeDestruct();
}

void UVestigeMoneyWidget::FollowWallet(UVestigeWalletComponent* InWallet)
{
	StopFollowingWallet();
	StopCount();
	ShownMoney = INDEX_NONE;
	if (!InWallet)
	{
		MoneyText->SetText(FText::GetEmpty());
		return;
	}

	InWallet->OnMoneyChanged.AddUObject(this, &UVestigeMoneyWidget::HandleMoneyChanged);
	Wallet = InWallet;
	ShowMoney(InWallet->GetMoney());
}

void UVestigeMoneyWidget::StopFollowingWallet()
{
	if (UVestigeWalletComponent* Followed = Wallet.Get())
	{
		Followed->OnMoneyChanged.RemoveAll(this);
	}
	Wallet.Reset();
}

void UVestigeMoneyWidget::HandleMoneyChanged(const FVestigeMoneyChange& Change)
{
	const bool bWasCounting = Count.IsCounting();
	StopCount();

	const bool bPayout = Change.Source.IsValid() && Change.Source.MatchesTag(VestigeGameplayTags::Money_Payout);
	const UWorld* World = GetWorld();
	if (bPayout && World && Count.Start(Change.OldMoney, Change.NewMoney, World->GetTimeSeconds(), CountTiming))
	{
		// The line shows the old total through the delay, which a second payout or a missed change leaves true.
		ShowMoney(Change.OldMoney);
		VESTIGE_LOG(this, LogVestige, Verbose, "Counting the payout from {From} to {To}.", Change.OldMoney, Change.NewMoney);
		// A delay of 0 would clear the timer instead of setting it, so the count starts on the next moment at the soonest.
		const float DelaySeconds = FMath::Max(static_cast<float>(Count.GetDelaySeconds()), UE_KINDA_SMALL_NUMBER);
		World->GetTimerManager().SetTimer(CountTimer, this, &UVestigeMoneyWidget::HandleCountTimer, DelaySeconds, false);
		OnCountStarted();
		return;
	}

	if (bWasCounting)
	{
		VESTIGE_LOG(this, LogVestige, Verbose, "A change of the money ended the count early, so the line shows {Money}.", Change.NewMoney);
	}
	ShowMoney(Change.NewMoney);
}

void UVestigeMoneyWidget::ShowMoney(int32 Money)
{
	if (Money == ShownMoney)
	{
		return;
	}

	ShownMoney = Money;
	MoneyText->SetText(FormatMoney(Money));
}

void UVestigeMoneyWidget::StopCount()
{
	Count.Stop();
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CountTimer);
	}
}

void UVestigeMoneyWidget::HandleCountTimer()
{
	if (const UWorld* World = GetWorld())
	{
		UpdateCount(World->GetTimeSeconds());
	}
}

void UVestigeMoneyWidget::UpdateCount(double Now)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeMoneyWidget::UpdateCount);

	if (!Count.IsCounting())
	{
		return;
	}

	const FVestigeMoneyCountStep Step = Count.Step(Now);
	ShowMoney(Step.Shown);
	if (Step.bTick)
	{
		PlayCountTick();
	}

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(CountTimer);
	}
	if (Step.bDone)
	{
		OnCountEnded();
	}
	else if (World)
	{
		CountTimer = World->GetTimerManager().SetTimerForNextTick(this, &UVestigeMoneyWidget::HandleCountTimer);
	}
}

void UVestigeMoneyWidget::PlayCountTick()
{
	if (CountTickSound)
	{
		UGameplayStatics::PlaySound2D(this, CountTickSound, 1.f, 1.f, 0.f, nullptr, nullptr, false);
	}
}

#if WITH_DEV_AUTOMATION_TESTS
void UVestigeMoneyWidget::FollowWalletForTests(UVestigeWalletComponent* InWallet)
{
	FollowWallet(InWallet);
}

bool UVestigeMoneyWidget::HasCountTimerForTests() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimerManager().IsTimerActive(CountTimer);
}

FText UVestigeMoneyWidget::GetMoneyTextForTests() const
{
	return MoneyText->GetText();
}
#endif

#undef LOCTEXT_NAMESPACE
