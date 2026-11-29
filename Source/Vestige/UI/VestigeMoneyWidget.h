// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CommonUserWidget.h"
#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Inventory/VestigeWalletComponent.h"
#include "UI/VestigeMoneyCount.h"
#include "VestigeMoneyWidget.generated.h"

class USoundBase;
class UTextBlock;

/**
 * The money line: the base of WBP_Money (Content/Vestige/UI), placed in WBP_Hud's status panel (Systems/06-UserInterface.md,
 * "The money line and the payout count"). Shows "Coins 250" for the wallet's money. When the shipping bin pays (a change whose
 * source is under Vestige.Money.Payout) the number counts up from the old total to the new one with a soft tick; every other
 * change shows at once, and ends a count on the true total. It finds the player's wallet itself and has no tick of its own: a
 * count runs on the world's timer manager, one timer at a time, and nothing runs between counts.
 */
UCLASS(Abstract, meta = (DisableNativeTick))
class UVestigeMoneyWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UVestigeMoneyWidget(const FObjectInitializer& ObjectInitializer);

	/** "Coins 250", with the amount in the player's number format ("Coins 1,500"). */
	static FText FormatMoney(int32 Money);

	/**
	 * Steps the count to Now (world time seconds) and shows what it says: the number, a tick when it says so, and the end. The
	 * timers call it; it is public so a test drives a count with chosen times.
	 */
	void UpdateCount(double Now);

	/** Whether a count runs, including its delay. */
	bool IsCounting() const { return Count.IsCounting(); }

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. Follows InWallet instead of the owning player state's, and shows its money at once. */
	void FollowWalletForTests(UVestigeWalletComponent* InWallet);

	/** For tests only. Whether a timer of the count is set. */
	bool HasCountTimerForTests() const;

	/** For tests only. The text shown. */
	FText GetMoneyTextForTests() const;
#endif

protected:
	/** Finds the wallet, follows it and shows its money at once. */
	virtual void NativeConstruct() override;

	/** Stops following the wallet and ends a count. */
	virtual void NativeDestruct() override;

	/**
	 * Plays one tick of the count: CountTickSound as a 2D sound, nothing without one. Virtual as a test and mod hook: the test
	 * widget counts the ticks instead of playing them, and a mod's widget can play its own.
	 */
	virtual void PlayCountTick();

	/** Test and mod hook, after a count has started (at the payout, before its delay): a Blueprint can pop or colour the line. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Money")
	void OnCountStarted();

	/** Test and mod hook, after a count has shown its last number, the total. Not called when another change ends the count early. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Money")
	void OnCountEnded();

private:
	void FollowWallet(UVestigeWalletComponent* InWallet);
	void StopFollowingWallet();

	/** Bound to the wallet's OnMoneyChanged: starts a count for a payout, shows the new total at once for any other change. */
	void HandleMoneyChanged(const FVestigeMoneyChange& Change);

	/** Sets the text only when Money is not the number already shown. */
	void ShowMoney(int32 Money);

	/** Ends a count and clears its timer. */
	void StopCount();

	/** The count's timer: steps at the world's time. */
	void HandleCountTimer();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MoneyText;

	/** The count's delay, duration, easing and tick interval. Tuned on WBP_Money's class defaults without a build. */
	UPROPERTY(EditDefaultsOnly, Category = "Count", meta = (AllowPrivateAccess = "true"))
	FVestigeMoneyCountTiming CountTiming;

	/** The tick, played for each change of the shown number. A hard reference, loaded with the HUD; swap the asset to change the sound. */
	UPROPERTY(EditDefaultsOnly, Category = "Count", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundBase> CountTickSound;

	TWeakObjectPtr<UVestigeWalletComponent> Wallet;
	FVestigeMoneyCount Count;
	FTimerHandle CountTimer;

	/** The number the text shows, or INDEX_NONE while it shows nothing. */
	int32 ShownMoney = INDEX_NONE;
};
