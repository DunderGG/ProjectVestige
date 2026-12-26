// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Engine/EngineTypes.h"
#include "VestigeGameplayAbility_UseTool.generated.h"

class UAbilitySystemComponent;
class UFarmField;
class UFarmingComponent;
class UFarmTargetingComponent;
class UVestigeInventoryComponent;
class UVestigeToolData;
struct FVestigeFeedbackReport;

/**
 * Base of every tool ability: what all tool uses share. A tool data asset names its subclass (UFarmGameplayAbility_Till...),
 * which UFarmingComponent grants while the tool is in hand, with the tool asset as the spec's source object. The subclass
 * says what the tool does to a tile (CanUseOn, UseOn) and may remember a press's refusal (OnPressRefused); this class runs
 * the uses and reports why a press changed nothing.
 *
 * One press of the use key is one activation. The first use happens at once; each use that changed the farm costs the
 * tool's StaminaCost through the game data's stamina cost effect and then takes the tool's UseSeconds (OutOfStaminaTimeScale times
 * as long while the player is out of stamina). While the key is held (the spec's InputPressed) the uses repeat: the next
 * starts when the last has finished, or when the target tile changes or the farmer lands, and only if it would change the
 * tile, so a repeat that would change nothing waits quietly. No use happens in the air. Releasing the key ends the
 * ability once a use under way has finished. One press made during a use on another tile than the use's is remembered: that
 * tile is worked once when the use ends, if the key is up by then.
 * A use locks its tile at the press, plays the tool's montage fitted to the use's time and changes the farm at the tool's
 * ImpactSeconds (at the press when that is 0), after a quiet re-check that drops the hit if the world no longer allows it.
 * While active it owns Vestige.State.UsingTool, which blocks every tool ability, so one tool use runs at a time.
 * Systems.md, section 9.
 */
UCLASS(Abstract)
class UVestigeGameplayAbility_UseTool : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UVestigeGameplayAbility_UseTool();

	/**
	 * How long one use of Tool takes for the player AbilitySystem belongs to, in seconds: the tool's UseSeconds,
	 * OutOfStaminaTimeScale times as long while the player is out of stamina.
	 */
	float GetUseSeconds(const UVestigeToolData& Tool, const UAbilitySystemComponent& AbilitySystem) const;

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/**
	 * Remembers a press made during a use on another tile than the use's, to work that tile when the use ends. The last press
	 * decides: one on the use's own tile, or with no target, only forgets an earlier one.
	 */
	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) override;

	/** The use key was released: ends the ability now if it is waiting, or once the use under way has finished. */
	virtual void InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) override;

	/** Always passes: an action works at any stamina, and the stamina set keeps a cost from taking it below zero. */
	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayTagContainer* OptionalRelevantTags) const override;

	/**
	 * The game data's stamina cost effect (UVestigeGameData), which ApplyCost applies. CostGameplayEffectClass stays unset: a
	 * C++ ability can't name a GE_ asset, and its class default object exists before the game data loads.
	 */
	virtual UGameplayEffect* GetCostGameplayEffect() const override;

	/** Spends the StaminaCost of the tool in use, through the cost effect's set-by-caller magnitude. */
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;

	/**
	 * Whether the tool can be used at all now, whatever tile is targeted: the watering can has water, say. Asked after the base
	 * has found a target tile and before CanUseOn, so the reasons come in the player's order (no target, the tool, the tile).
	 * Changes nothing and reports nothing. When it returns false it must set OutFailure, which the base reports the first time
	 * in an activation and waits quietly after that, like a target that can't be worked. OutFailure is never null. True by default.
	 */
	virtual bool CanUseToolNow(FVestigeFeedbackReport* OutFailure) const { return true; }

	/**
	 * Whether a use would change the tile at Tile (column X, row Y) of the field now. Changes nothing and reports nothing.
	 * When it returns false and OutFailure isn't null, sets it to why: a feedback report (a Vestige.Feedback tag and the values
	 * its text uses), which the base reports on the press. Every false must give a reason. A repeat passes nullptr, so values
	 * that cost something to build are built only when OutFailure isn't null.
	 */
	virtual bool CanUseOn(const FIntPoint& Tile, FVestigeFeedbackReport* OutFailure) const
		PURE_VIRTUAL(UVestigeGameplayAbility_UseTool::CanUseOn, return false;);

	/**
	 * The press chose Tile and a use will change it, at the tool's impact. Lets a subclass remember what its UseOn reads from
	 * the hand, since the player may switch items before the impact. Nothing by default. Must not end the ability.
	 */
	virtual void LockUse(const FIntPoint& Tile) {}

	/**
	 * Whether CanUseOn and UseOn are being asked for the impact of a use (the tile and what LockUse remembered), not for the
	 * press, which reads the hand. Always true inside UseOn.
	 */
	bool IsAtImpact() const { return bAtImpact; }

	/**
	 * Uses the tool on the tile at Tile of the field, after CanUseOn said it would change it. Returns whether the farm
	 * changed; a use that changed nothing costs nothing. Reports nothing. Only called while the ability is active.
	 */
	virtual bool UseOn(const FIntPoint& Tile) PURE_VIRTUAL(UVestigeGameplayAbility_UseTool::UseOn, return false;);

	/**
	 * The press's CanUseOn refused Tile with Refusal, which the base reports right after this call, so a subclass can remember
	 * what the player is told. Not called for a repeat, nor for the base's own Tool.NoTarget. Must not end the ability or change
	 * the farm. Does nothing by default.
	 */
	virtual void OnPressRefused(const FIntPoint& Tile, const FVestigeFeedbackReport& Refusal) {}

	/**
	 * A press made during the last use takes effect now: a subclass forgets what it kept for the press before. Must not end the
	 * ability. Nothing by default.
	 */
	virtual void OnNewPress() {}

	/** For CanUseOn: sets OutFailure to Reason with Arguments, the values its text uses, when it isn't null, and returns false. */
	static bool FailBecause(FVestigeFeedbackReport* OutFailure, const FGameplayTag& Reason, FFormatNamedArguments Arguments = {});

	/** The tool this ability was granted for: the spec's source object. Null only if the spec has none. */
	const UVestigeToolData* GetTool() const;

	/** The field the farmer works, or nullptr if the level has no grid or the ability isn't active. */
	UFarmField* GetField() const;

	/** The avatar's farming component while the ability is active, else nullptr: the crops and the extension points. */
	UFarmingComponent* GetFarming() const { return Farming.Get(); }

	/** The inventory on the ability system's owner, the player state, or nullptr if it has none. */
	UVestigeInventoryComponent* GetInventory() const;

	/** The hotbar slot selected now, or INDEX_NONE without an inventory. */
	int32 GetSelectedSlot() const;

	/**
	 * For UseOn, after a use that changed the farm: executes CueTag on the owner's ability system at the centre of Tile, the
	 * avatar as instigator and the tool as source object. Does nothing without a grid.
	 */
	void ExecuteCueAtTile(const FGameplayTag& CueTag, const FIntPoint& Tile) const;

private:
	/** What the ability is doing, so an event that arrives at the wrong moment is ignored. */
	enum class EUseStep : uint8
	{
		/** Not active. */
		Idle,
		/** Inside UseOn or the reports after it. */
		Using,
		/** The press locked the tile and the tool hasn't met the soil yet. */
		WaitingForImpact,
		/** A use changed the farm and its time hasn't passed yet. */
		WaitingOutUse,
		/** The key is held and the target can't be worked: waiting for another target. */
		WaitingForTarget,
		/** The key is held in the air: waiting for the farmer to walk again. */
		WaitingForLanding
	};

	/** A press made during a use: the tile targeted and the hotbar slot selected then. */
	struct FRememberedPress
	{
		FIntPoint Tile = FIntPoint::ZeroValue;
		int32 Slot = INDEX_NONE;
	};

	/**
	 * Starts the next use: the first after the press, a repeat while the key is held, or the one a remembered press asked for.
	 * Works PressedTile if set, else the target tile. Ends the ability when there is no use to start.
	 */
	void StartNextUse(const TOptional<FIntPoint>& PressedTile = {});

	/** Whether Press can still be worked: the same slot, the grant not taken back, and the tile still next to the farmer. */
	bool IsStillWanted(const FRememberedPress& Press) const;

	/** Waits for another target while the key is held, or ends the ability. Either way a remembered press is forgotten. */
	void WaitForTargetOrEnd();

	/** Whether the use key is held now, read from the spec on every decision. */
	bool IsKeyHeld() const;

	/** Whether the avatar is in the air (jumping or falling). */
	bool IsInTheAir() const;

	/** Starts the tool's montage over UseTime seconds, if the tool has one loaded and UseTime is above 0. */
	void PlayUseMontage(const UVestigeToolData& Tool, float UseTime);

	/** The tool meets the soil. Bound to a WaitDelay task. Checks again, quietly, then lands the use or drops it. */
	UFUNCTION()
	void LandImpact();

	/**
	 * Whether the use locked at the press can still land: the grant wasn't released, the tool and the tile still allow it.
	 * Reports nothing.
	 */
	bool CanStillLand();

	/** Uses the tool on LockedTile and, if the farm changed, pays for the use and waits out the rest of its time. */
	void LandUse();

	/** The use's time has passed: repeats while the key is held, else works a remembered press. Bound to a WaitDelay task. */
	UFUNCTION()
	void FinishUse();

	/** The farmer walks again after being in the air. Bound to a WaitMovementModeChange task. */
	UFUNCTION()
	void ContinueAfterLanding(EMovementMode NewMovementMode);

	/** Bound to the targeting component's OnTargetTileChanged while the ability is active. */
	void ContinueAfterTargetChange(const TOptional<FIntPoint>& Tile);

	/** Ends this activation. */
	void EndUse();

	/**
	 * On the press: reports Report, a Vestige.Feedback tag and its values, for the player through UVestigeFeedbackSubsystem.
	 * Returns whether the ability is still active, since a listener may end it.
	 */
	bool ReportFeedback(const FVestigeFeedbackReport& Report);

	/** How many times as long a use takes while the player is out of stamina. */
	UPROPERTY(EditDefaultsOnly, Category = "Stamina", meta = (AllowPrivateAccess = "true", ClampMin = 1))
	float OutOfStaminaTimeScale = 2.f;

	/** The avatar's farming and targeting components, found on activation and forgotten when the ability ends. */
	TWeakObjectPtr<UFarmingComponent> Farming;
	TWeakObjectPtr<UFarmTargetingComponent> Targeting;

	FDelegateHandle TargetChangedHandle;

	EUseStep Step = EUseStep::Idle;

	/** The tile the press locked, and how long the use takes and when its impact comes, in seconds from its start. */
	FIntPoint LockedTile = FIntPoint::ZeroValue;
	float LockedUseTime = 0.f;
	float LockedImpactTime = 0.f;

	/** The last press made during the use under way, if it targeted another tile. See InputPressed. */
	TOptional<FRememberedPress> RememberedPress;

	/** True while CanUseOn and UseOn are asked for the impact. See IsAtImpact. */
	bool bAtImpact = false;

	/** Set from activation until the first try, which reports why when the tool can't change the target. */
	bool bFirstTry = false;

	/** Whether this activation has reported CanUseToolNow's refusal, so a held key says it once. Reset on a new press. */
	bool bToolRefusalReported = false;
};
