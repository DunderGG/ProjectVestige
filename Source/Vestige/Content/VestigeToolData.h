// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Content/VestigeContentData.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "VestigeToolData.generated.h"

class UAnimMontage;
class UGameplayAbility;
class UStaticMesh;

/**
 * The definition of one tool: the ability that is its behaviour, how it looks in the hand and what a use costs,
 * plus the ID and name every content asset has. One asset per tool, found through the Asset Manager by its ContentId.
 * The farming component grants the tool's ability while the tool is in hand, with this asset as the ability's source.
 */
UCLASS()
class UVestigeToolData : public UVestigeContentData
{
	GENERATED_BODY()

public:
	/** The primary asset type tools are registered under in Config/DefaultGame.ini. */
	static const FPrimaryAssetType AssetType;

	/** The ability that does what the tool does, or nullptr if none is set. */
	TSubclassOf<UGameplayAbility> GetAbility() const { return Ability; }

	float GetStaminaCost() const { return StaminaCost; }
	float GetUseSeconds() const { return UseSeconds; }

	/** When in a use the tool meets the soil, in seconds from its start. 0 changes the farm at the press. */
	float GetImpactSeconds() const { return ImpactSeconds; }

	/** The mesh shown in the farmer's hand, or nullptr if the tool has none or it isn't loaded. */
	UStaticMesh* GetHeldMesh() const;

	/** The montage the farmer plays during a use, or nullptr if the tool has none or it isn't loaded. */
	UAnimMontage* GetUseMontage() const;

	/**
	 * The cue this tool executes in place of BaseCue, or BaseCue itself when the tool has no override for it. A tool's way
	 * to swap an action's effects and sound (Docs/Systems/15-EffectsAndFeedback.md).
	 */
	FGameplayTag GetCueFor(const FGameplayTag& BaseCue) const;

#if WITH_EDITOR
	/** Reports a missing or abstract Ability, an ImpactSeconds above UseSeconds and a cue override that isn't a child of its action's cue. */
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only. Tools get their ability in the editor. */
	void SetAbilityForTests(TSubclassOf<UGameplayAbility> InAbility) { Ability = InAbility; }

	/** For tests only. */
	void SetImpactSecondsForTests(float InSeconds) { ImpactSeconds = InSeconds; }

	/** For tests only. */
	void SetCueOverridesForTests(TMap<FGameplayTag, FGameplayTag> InOverrides) { CueOverrides = MoveTemp(InOverrides); }

	/** For tests only, to put back what a test replaced. */
	const TMap<FGameplayTag, FGameplayTag>& GetCueOverridesForTests() const { return CueOverrides; }
#endif

protected:
	virtual FPrimaryAssetType GetContentType() const override { return AssetType; }

private:
	/**
	 * What the tool does: a tool ability (a subclass of Vestige Gameplay Ability Use Tool, such as Farm Gameplay Ability
	 * Till), granted while the tool is in hand. A new tool behaviour is a new ability class.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Tool", meta = (AllowPrivateAccess = "true", AllowAbstract = "false"))
	TSubclassOf<UGameplayAbility> Ability;

	/** Stamina one use takes. A use that changes nothing on the farm costs nothing. */
	UPROPERTY(EditDefaultsOnly, Category = "Tool", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float StaminaCost = 0.f;

	/** How long one use takes, in seconds, before the next can start. Longer while the player is out of stamina. */
	UPROPERTY(EditDefaultsOnly, Category = "Tool", meta = (AllowPrivateAccess = "true", ClampMin = 0, Units = "s"))
	float UseSeconds = 0.4f;

	/**
	 * When in a use the tool meets the soil, in seconds from the start of the use (scaled with it while the player is out of
	 * stamina). The farm changes, and its sound and effects play, then. 0 changes the farm at the press.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Tool", meta = (AllowPrivateAccess = "true", ClampMin = 0, Units = "s"))
	float ImpactSeconds = 0.f;

	/** Mesh held in the right hand. The farmer Blueprint's HeldTool component sets its grip offset and rotation. */
	UPROPERTY(EditDefaultsOnly, Category = "Visuals", meta = (AllowPrivateAccess = "true", AssetBundles = "Visuals"))
	TSoftObjectPtr<UStaticMesh> HeldMesh;

	/**
	 * The farmer's animation for one use, in the UpperBody slot, played over the use's time. Empty: no animation. Loaded with the
	 * content, never during play.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Visuals", meta = (AllowPrivateAccess = "true", AssetBundles = "Visuals"))
	TSoftObjectPtr<UAnimMontage> UseMontage;

	/**
	 * Cues this tool executes in place of an action's own: the key is the action's cue (GameplayCue.Farm.Till), the value a
	 * child tag of it, whose notify a mod ships. A missing notify falls back to the action's cue.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Visuals", meta = (AllowPrivateAccess = "true", Categories = "GameplayCue.Farm"))
	TMap<FGameplayTag, FGameplayTag> CueOverrides;
};
