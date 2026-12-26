// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Farming/VestigeGameplayAbility_UseTool.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Animation/AnimMontage.h"
#include "Abilities/Tasks/AbilityTask_WaitMovementModeChange.h"
#include "AbilitySystem/VestigeGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Content/VestigeGameData.h"
#include "Content/VestigeToolData.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmLog.h"
#include "Farming/FarmingComponent.h"
#include "Farming/FarmTargetingComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Inventory/VestigeInventoryComponent.h"

namespace VestigeUseTool
{
	/** Single-player: there is no other machine to tell when a use ends. */
	constexpr bool bReplicateEndAbility = false;
}

UVestigeGameplayAbility_UseTool::UVestigeGameplayAbility_UseTool()
{
	// One instance per grant, reused for every use and every press, so a use creates only its wait task.
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	// Single-player: the ability runs where it is activated, with nothing predicted or sent to a server.
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;

	SetAssetTags(FGameplayTagContainer(VestigeGameplayTags::Ability_UseTool));

	// One tool use at a time, across every tool: the old tool's ability may still be finishing a use after a switch.
	ActivationOwnedTags.AddTag(VestigeGameplayTags::State_UsingTool);
	ActivationBlockedTags.AddTag(VestigeGameplayTags::State_UsingTool);
}

float UVestigeGameplayAbility_UseTool::GetUseSeconds(const UVestigeToolData& Tool, const UAbilitySystemComponent& AbilitySystem) const
{
	const bool bOutOfStamina = AbilitySystem.HasMatchingGameplayTag(VestigeGameplayTags::State_OutOfStamina);
	return Tool.GetUseSeconds() * (bOutOfStamina ? OutOfStaminaTimeScale : 1.f);
}

void UVestigeGameplayAbility_UseTool::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	// No call to the base class, which only runs a Blueprint's activation graph.
	const AActor* Avatar = ActorInfo->AvatarActor.Get();
	UFarmingComponent* FarmingComponent = Avatar ? Avatar->FindComponentByClass<UFarmingComponent>() : nullptr;
	UFarmTargetingComponent* TargetingComponent = Avatar ? Avatar->FindComponentByClass<UFarmTargetingComponent>() : nullptr;
	if (!FarmingComponent || !TargetingComponent || !GetTool())
	{
		EndUse();
		return;
	}
	Farming = FarmingComponent;
	Targeting = TargetingComponent;
	TargetChangedHandle =
		TargetingComponent->OnTargetTileChanged.AddUObject(this, &UVestigeGameplayAbility_UseTool::ContinueAfterTargetChange);
	bFirstTry = true;
	bToolRefusalReported = false;
	StartNextUse();
}

void UVestigeGameplayAbility_UseTool::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// Before the base class, which may remove the spec this ability was granted with.
	if (UFarmTargetingComponent* TargetingComponent = Targeting.Get())
	{
		TargetingComponent->OnTargetTileChanged.Remove(TargetChangedHandle);
	}
	TargetChangedHandle.Reset();
	Targeting.Reset();
	Farming.Reset();
	Step = EUseStep::Idle;
	RememberedPress.Reset();
	bAtImpact = false;
	bFirstTry = false;
	bToolRefusalReported = false;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UVestigeGameplayAbility_UseTool::InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo)
{
	if (Step != EUseStep::WaitingForImpact && Step != EUseStep::WaitingOutUse)
	{
		return;
	}

	// A press on the tile being worked isn't kept, so a quick double press never soaks it.
	RememberedPress.Reset();
	const UFarmTargetingComponent* TargetingComponent = Targeting.Get();
	const TOptional<FIntPoint> Target = TargetingComponent ? TargetingComponent->GetTargetTile() : TOptional<FIntPoint>();
	if (Target && *Target != LockedTile)
	{
		RememberedPress = FRememberedPress{*Target, GetSelectedSlot()};
	}
}

void UVestigeGameplayAbility_UseTool::InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo)
{
	// A use under way finishes its time first, and FinishUse sees the key is no longer held.
	if (Step == EUseStep::WaitingForTarget || Step == EUseStep::WaitingForLanding)
	{
		EndUse();
	}
}

bool UVestigeGameplayAbility_UseTool::CheckCost(
	const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	return true;
}

UGameplayEffect* UVestigeGameplayAbility_UseTool::GetCostGameplayEffect() const
{
	const TSubclassOf<UGameplayEffect> CostEffect = UVestigeGameData::Get().GetStaminaCostEffect();
	return CostEffect ? CostEffect->GetDefaultObject<UGameplayEffect>() : nullptr;
}

void UVestigeGameplayAbility_UseTool::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	const UVestigeToolData* Tool = GetTool();
	const TSubclassOf<UGameplayEffect> CostEffect = UVestigeGameData::Get().GetStaminaCostEffect();
	if (!Tool || !CostEffect)
	{
		return;
	}

	const FGameplayEffectSpecHandle Spec =
		MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo, CostEffect, GetAbilityLevel(Handle, ActorInfo));
	if (!Spec.IsValid())
	{
		return;
	}
	Spec.Data->SetSetByCallerMagnitude(VestigeGameplayTags::Data_StaminaCost, -Tool->GetStaminaCost());
	ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, Spec);
}

void UVestigeGameplayAbility_UseTool::StartNextUse(const TOptional<FIntPoint>& PressedTile)
{
	const bool bFirst = bFirstTry;
	bFirstTry = false;

	if (IsInTheAir())
	{
		if (!IsKeyHeld())
		{
			EndUse();
			return;
		}
		Step = EUseStep::WaitingForLanding;
		UAbilityTask_WaitMovementModeChange* Landing =
			UAbilityTask_WaitMovementModeChange::CreateWaitMovementModeChange(this, MOVE_Walking);
		Landing->OnChange.AddDynamic(this, &UVestigeGameplayAbility_UseTool::ContinueAfterLanding);
		Landing->ReadyForActivation();
		return;
	}

	const UFarmTargetingComponent* TargetingComponent = Targeting.Get();
	const TOptional<FIntPoint> AimedTile = TargetingComponent ? TargetingComponent->GetTargetTile() : TOptional<FIntPoint>();
	const TOptional<FIntPoint> Target = PressedTile ? PressedTile : AimedTile;
	const UFarmField* TargetField = GetField();
	if (!Target || !TargetField)
	{
		if (bFirst && !ReportFeedback({VestigeGameplayTags::Feedback_Tool_NoTarget, {}}))
		{
			return;
		}
		WaitForTargetOrEnd();
		return;
	}
	if (TargetField->IsOccupied(*Target))
	{
		if (bFirst && !ReportFeedback({VestigeGameplayTags::Feedback_Farm_TileOccupied, {}}))
		{
			return;
		}
		WaitForTargetOrEnd();
		return;
	}

	// The tool itself may be unusable (an empty can). Said the first time in an activation, on the press or on a repeat, so a held
	// key reports once; a new press reports again.
	FVestigeFeedbackReport ToolRefusal;
	if (!CanUseToolNow(&ToolRefusal))
	{
		ensureMsgf(ToolRefusal.Tag.IsValid(), TEXT("%s::CanUseToolNow returned false without a reason."), *GetClass()->GetName());
		if (!bToolRefusalReported)
		{
			bToolRefusalReported = true;
			if (!ReportFeedback(ToolRefusal))
			{
				return;
			}
		}
		WaitForTargetOrEnd();
		return;
	}

	// Only the press says why the tool can't change the target; a repeat waits quietly, so a held key doesn't report on
	// every tile.
	FVestigeFeedbackReport Failure;
	if (!CanUseOn(*Target, bFirst ? &Failure : nullptr))
	{
		if (bFirst)
		{
			ensureMsgf(Failure.Tag.IsValid(), TEXT("%s::CanUseOn returned false without a reason."), *GetClass()->GetName());
			OnPressRefused(*Target, Failure);
			if (!ReportFeedback(Failure))
			{
				return;
			}
		}
		WaitForTargetOrEnd();
		return;
	}

	// Timed before the cost is paid, so the use that empties the stamina still runs at full speed.
	const UVestigeToolData* Tool = GetTool();
	const UAbilitySystemComponent* AbilitySystem = GetAbilitySystemComponentFromActorInfo();
	const float Seconds = Tool && AbilitySystem ? GetUseSeconds(*Tool, *AbilitySystem) : 0.f;

	// The tile the use changes is the one targeted now, even if the farmer turns before the impact. The impact scales with the
	// use, so a slow use (out of stamina) keeps the animation's shape.
	LockedTile = *Target;
	LockedUseTime = Seconds;
	const float ToolSeconds = Tool ? Tool->GetUseSeconds() : 0.f;
	LockedImpactTime = ToolSeconds > 0.f ? FMath::Min(Tool->GetImpactSeconds() * Seconds / ToolSeconds, Seconds) : 0.f;
	LockUse(LockedTile);

	// The report runs other code that may end this ability, as UseOn may.
	Step = EUseStep::Using;
	if (UFarmingComponent* Reporter = Farming.Get())
	{
		Reporter->ReportUseStarted(LockedTile);
	}
	if (!IsActive())
	{
		return;
	}

	if (Tool)
	{
		PlayUseMontage(*Tool, Seconds);
	}

	if (LockedImpactTime > 0.f)
	{
		Step = EUseStep::WaitingForImpact;
		UAbilityTask_WaitDelay* WaitForImpact = UAbilityTask_WaitDelay::WaitDelay(this, LockedImpactTime);
		WaitForImpact->OnFinish.AddDynamic(this, &UVestigeGameplayAbility_UseTool::LandImpact);
		WaitForImpact->ReadyForActivation();
		return;
	}
	LandUse();
}

void UVestigeGameplayAbility_UseTool::PlayUseMontage(const UVestigeToolData& Tool, float UseTime)
{
	UAnimMontage* Montage = Tool.GetUseMontage();
	if (!Montage || UseTime <= 0.f || Montage->GetPlayLength() <= 0.f)
	{
		return;
	}

	// Fitted to the use, so the montage ends with it. The task's callbacks are bound to no rule; the montage blends out with the
	// ability.
	const float Rate = Montage->GetPlayLength() / UseTime;
	UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, Montage, Rate);
	Task->ReadyForActivation();
}

void UVestigeGameplayAbility_UseTool::LandImpact()
{
	if (Step != EUseStep::WaitingForImpact)
	{
		return;
	}

	// The world can change during the wind-up, so a use that no longer applies is dropped: no change, no cost, no cue, no report.
	if (!CanStillLand())
	{
		if (IsActive())
		{
			WaitForTargetOrEnd();
		}
		return;
	}
	LandUse();
}

bool UVestigeGameplayAbility_UseTool::CanStillLand()
{
	// Switching to an item with another tool releases this grant (it ends with the use), which drops the hit.
	const FGameplayAbilitySpec* Spec = GetCurrentAbilitySpec();
	const UFarmField* TargetField = GetField();
	if (!IsActive() || !Spec || Spec->RemoveAfterActivation || !TargetField || TargetField->IsOccupied(LockedTile))
	{
		return false;
	}

	FVestigeFeedbackReport Discarded;
	TGuardValue<bool> AtImpact(bAtImpact, true);
	return CanUseToolNow(&Discarded) && CanUseOn(LockedTile, nullptr);
}

void UVestigeGameplayAbility_UseTool::LandUse()
{
	// UseOn and the reports run other code (the field's change event, Blueprint handlers) that may end this ability.
	Step = EUseStep::Using;
	bool bChanged = false;
	{
		TGuardValue<bool> AtImpact(bAtImpact, true);
		bChanged = UseOn(LockedTile);
	}
	if (!IsActive())
	{
		return;
	}
	if (!bChanged)
	{
		// Nothing runs between CanUseOn and UseOn, so they disagree: a bug in the subclass.
		VESTIGE_LOG(this, LogFarm, Warning, "{Ability} changed nothing on tile {Tile}, though its CanUseOn said it would.",
			GetClass()->GetName(), LockedTile.ToString());
		WaitForTargetOrEnd();
		return;
	}

	CommitAbilityCost(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo);
	const UVestigeToolData* Tool = GetTool();
	if (UFarmingComponent* Reporter = Farming.Get(); Reporter && Tool)
	{
		Reporter->ReportToolUsed(*Tool, LockedTile);
	}
	if (!IsActive())
	{
		return;
	}

	Step = EUseStep::WaitingOutUse;
	UAbilityTask_WaitDelay* Wait = UAbilityTask_WaitDelay::WaitDelay(this, FMath::Max(LockedUseTime - LockedImpactTime, 0.f));
	Wait->OnFinish.AddDynamic(this, &UVestigeGameplayAbility_UseTool::FinishUse);
	Wait->ReadyForActivation();
}

void UVestigeGameplayAbility_UseTool::WaitForTargetOrEnd()
{
	// Reached after a dropped hit too, where a press kept past it would work an old tile after a later use.
	RememberedPress.Reset();
	if (IsKeyHeld())
	{
		Step = EUseStep::WaitingForTarget;
		return;
	}
	EndUse();
}

bool UVestigeGameplayAbility_UseTool::IsKeyHeld() const
{
	// The spec may be gone if the ability is being removed, so it is looked up each time rather than kept.
	const FGameplayAbilitySpec* Spec = GetCurrentAbilitySpec();
	return Spec && Spec->InputPressed;
}

bool UVestigeGameplayAbility_UseTool::IsInTheAir() const
{
	const UCharacterMovementComponent* Movement =
		CurrentActorInfo ? Cast<UCharacterMovementComponent>(CurrentActorInfo->MovementComponent.Get()) : nullptr;
	return Movement && Movement->IsFalling();
}

void UVestigeGameplayAbility_UseTool::FinishUse()
{
	if (Step != EUseStep::WaitingOutUse)
	{
		return;
	}
	const TOptional<FRememberedPress> Press = RememberedPress;
	RememberedPress.Reset();
	if (Press)
	{
		// A new press, whether its key is still held or not, so what was kept for the press before no longer counts.
		bToolRefusalReported = false;
		OnNewPress();
	}
	if (IsKeyHeld())
	{
		StartNextUse();
		return;
	}
	if (!Press || !IsStillWanted(*Press))
	{
		EndUse();
		return;
	}
	StartNextUse(Press->Tile);
}

bool UVestigeGameplayAbility_UseTool::IsStillWanted(const FRememberedPress& Press) const
{
	const FGameplayAbilitySpec* Spec = GetCurrentAbilitySpec();
	const UFarmTargetingComponent* TargetingComponent = Targeting.Get();
	return Spec && !Spec->RemoveAfterActivation && Press.Slot == GetSelectedSlot() && TargetingComponent
		&& !TargetingComponent->GetDirectionToNeighbour(Press.Tile).IsZero();
}

int32 UVestigeGameplayAbility_UseTool::GetSelectedSlot() const
{
	const UVestigeInventoryComponent* Inventory = GetInventory();
	return Inventory ? Inventory->GetSelectedHotbarSlot() : INDEX_NONE;
}

void UVestigeGameplayAbility_UseTool::ContinueAfterLanding(EMovementMode NewMovementMode)
{
	if (Step == EUseStep::WaitingForLanding)
	{
		StartNextUse();
	}
}

void UVestigeGameplayAbility_UseTool::ContinueAfterTargetChange(const TOptional<FIntPoint>& Tile)
{
	// Only while waiting for one: during a use the next try reads the target anyway.
	if (Step == EUseStep::WaitingForTarget)
	{
		StartNextUse();
	}
}

void UVestigeGameplayAbility_UseTool::EndUse()
{
	constexpr bool bWasCancelled = false;
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, VestigeUseTool::bReplicateEndAbility, bWasCancelled);
}

const UVestigeToolData* UVestigeGameplayAbility_UseTool::GetTool() const
{
	return Cast<UVestigeToolData>(GetCurrentSourceObject());
}

UFarmField* UVestigeGameplayAbility_UseTool::GetField() const
{
	const UFarmTargetingComponent* TargetingComponent = Targeting.Get();
	const AFarmGrid* Grid = TargetingComponent ? TargetingComponent->GetGrid() : nullptr;
	return Grid ? Grid->GetField() : nullptr;
}

UVestigeInventoryComponent* UVestigeGameplayAbility_UseTool::GetInventory() const
{
	const AActor* Owner = CurrentActorInfo ? CurrentActorInfo->OwnerActor.Get() : nullptr;
	return Owner ? Owner->FindComponentByClass<UVestigeInventoryComponent>() : nullptr;
}

void UVestigeGameplayAbility_UseTool::ExecuteCueAtTile(const FGameplayTag& CueTag, const FIntPoint& Tile) const
{
	UAbilitySystemComponent* AbilitySystem = GetAbilitySystemComponentFromActorInfo();
	const UFarmTargetingComponent* TargetingComponent = Targeting.Get();
	const AFarmGrid* Grid = TargetingComponent ? TargetingComponent->GetGrid() : nullptr;
	if (!AbilitySystem || !Grid)
	{
		return;
	}

	FGameplayCueParameters CueParameters;
	CueParameters.Location = Grid->GetTileTransform(Tile).GetLocation();
	CueParameters.Instigator = GetAvatarActorFromActorInfo();
	const UVestigeToolData* Tool = GetTool();
	CueParameters.SourceObject = Tool;

	// The tool's own cue for this action, if it has one; an override whose tag isn't registered (a mod's missing tag file) loads as
	// an invalid tag, which leaves the action's cue.
	AbilitySystem->ExecuteGameplayCue(Tool ? Tool->GetCueFor(CueTag) : CueTag, CueParameters);
}

bool UVestigeGameplayAbility_UseTool::FailBecause(
	FVestigeFeedbackReport* OutFailure, const FGameplayTag& Reason, FFormatNamedArguments Arguments)
{
	if (OutFailure)
	{
		OutFailure->Tag = Reason;
		OutFailure->Arguments = MoveTemp(Arguments);
	}
	return false;
}

bool UVestigeGameplayAbility_UseTool::ReportFeedback(const FVestigeFeedbackReport& Report)
{
	// The report runs other code (the HUD, Blueprint listeners later) that may end this ability, as UseOn may.
	Step = EUseStep::Using;
	if (Report.Tag.IsValid())
	{
		UVestigeFeedbackSubsystem::Report(GetWorld(), Report.Tag, Report.Arguments);
	}
	return IsActive();
}
