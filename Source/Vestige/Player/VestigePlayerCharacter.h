// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "Player/VestigeKeyHints.h"
#include "VestigePlayerCharacter.generated.h"

class UAbilitySystemComponent;
class UCameraComponent;
class USpringArmComponent;
class UEnhancedInputComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UFarmingComponent;
class UFarmPlacementComponent;
class UFarmTargetingComponent;
class UVestigeInputConfig;
class UVestigeInventoryComponent;
class UVestigeInteractionComponent;
class UFarmTargetHighlightComponent;
class UInputAction;
class UInputMappingContext;
class UStaticMesh;
class UStaticMeshComponent;
class UVestigeConversationComponent;
struct FGameplayTag;
struct FInputActionValue;

DECLARE_MULTICAST_DELEGATE(FOnVestigeBagRequested);

/** A mapping context the pawn adds to its player while it is possessed, and its priority. */
USTRUCT()
struct FVestigeMappingContextAndPriority
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<const UInputMappingContext> MappingContext = nullptr;

	/** Where two contexts map the same key, the higher priority wins. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	int32 Priority = 0;
};

/**
 * The playable farmer and its camera rig. BP_PlayerCharacter supplies the mesh and animations.
 * Owns its input setup: binds the actions of its input config by tag to the components that own them, adds its mapping
 * contexts to its player while possessed, and describes the keys for the HUD's hotbar and prompt (Systems.md, section 5). Its
 * abilities live on the player state, which outlives it; it only hands out that ability system, so code that has the pawn
 * finds it the engine's usual way.
 */
UCLASS()
class AVestigePlayerCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AVestigePlayerCharacter(const FObjectInitializer& ObjectInitializer);

	/** The ability system on the player state, or nullptr while no player state is set. */
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	/** Also lets the view aim while there is no movement input: the controller calls this every frame, after it has applied the look input. */
	virtual void FaceRotation(FRotator NewControlRotation, float DeltaTime = 0.f) override;

	/**
	 * The key of each hotbar slot on Device, in slot order, one text per slot (the hotbar's first nine at most): the slot's
	 * short key name on the keyboard, and empty for a slot without a key. The gamepad has no slot keys, it steps, so every text
	 * is empty there (see GetHotbarStepKeys).
	 */
	TArray<FText> GetHotbarSlotKeys(EVestigeHintDevice Device) const;

	/**
	 * The keys that step the hotbar back and forward on Device, for the gamepad's row ("LB", "RB"). Empty texts, and false,
	 * when Device has no such key or there is no input config.
	 */
	bool GetHotbarStepKeys(EVestigeHintDevice Device, FText& OutPrevious, FText& OutNext) const;

	/**
	 * The keys that step the focused interactable through its offers on Device, as one text: "Q / R", or "D-pad". Empty when Device
	 * lacks either key or there is no input config.
	 */
	FText GetStepKeys(EVestigeHintDevice Device) const;

	/**
	 * The short key name on Device of the input action registered under InputTag in the input config (Input_UseTool, Input_Bag,
	 * Input_Interact...), from the mapping contexts. Empty without an input config, an action for the tag, or a key on Device.
	 */
	FText GetActionKey(const FGameplayTag& InputTag, EVestigeHintDevice Device) const;

	/** The key on Device that opens the bag, for the bag screen's hint. Empty without one. */
	FText GetBagKey(EVestigeHintDevice Device) const;

	/**
	 * Whether the use key does something with the item in hand: it is a placeable, or its tool fragment names a tool the content
	 * catalogue has. Asked the way BeginUsingItem routes the press, so a harvested crop or an empty hand is false.
	 */
	bool HasUseForItemInHand() const;

	/** The key on Device that interacts, for the prompt shown next to an interactable. Empty without an input config. */
	FText GetInteractKey(EVestigeHintDevice Device) const;

	/**
	 * The bag key (Tab, gamepad Y) or the bag action: nothing while a talk runs; otherwise lets go of a held tool use, as a release
	 * would, and broadcasts OnBagRequested. The farmer knows no widget; the HUD listens and pushes the bag screen.
	 */
	void RequestBag();

	/** Broadcast when the player asks for the bag and may have it. */
	FOnVestigeBagRequested OnBagRequested;

	/**
	 * How much of a movement input held for HeldSeconds reaches the movement component: rising evenly from 0 at the press
	 * to 1 after RampSeconds.
	 */
	static float GetMoveInputScale(float HeldSeconds, float RampSeconds);

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only: the mesh shown in the hand. */
	UStaticMesh* GetHeldToolMeshForTests() const;

	/** For tests only: binds the input to TestInputComponent as possession does. Without a controller no context is added. */
	void SetupPlayerInputComponentForTests(UInputComponent& TestInputComponent);

	const UVestigeInputConfig* GetInputConfigForTests() const { return InputConfig; }
	const TArray<FVestigeMappingContextAndPriority>& GetMappingContextsForTests() const { return MappingContexts; }
#endif

protected:
	virtual void BeginPlay() override;

	/** Binds the input config's actions, then adds MappingContexts to the player. */
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Releases a held use key and removes MappingContexts while the old controller is known, so contexts never stack. */
	virtual void UnPossessed() override;

	/** Follows the player state's conversation component, so the farmer turns to the speaker when a talk starts. */
	virtual void PossessedBy(AController* NewController) override;

private:
	/** Aim before easing the walk so a tap can turn the farmer with barely a step. */
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	/**
	 * Aims the targeting component along WorldDirection and makes the movement component turn the farmer to the aim when there is
	 * no movement input. Move and the start of a talk both turn the farmer this way. The view then has to turn again before it aims.
	 */
	void FaceDirection(const FVector& WorldDirection);

	/** Aims along the view at ViewYaw once it has turned ViewAimDegrees since the last movement input, unless the use key is held. */
	void AimWithView(double ViewYaw);

	/** Takes the aim back from the view, which has to turn ViewAimDegrees from where it is at its next update before it aims again. */
	void StopAimingWithView();

	/** Turns the farmer to the aim while there is no movement input. Bound to the interaction component's OnInteracting. */
	void TurnToAim();

	/** Turns the farmer to the neighbouring tile Tile while there is no movement input. Bound to OnToolUseStarted. */
	void TurnToTile(const FIntPoint& Tile);

	/** Turns the farmer toward the speaker of the talk that has just started. Bound to the conversation component's OnConversationStarted. */
	void FaceSpeaker();

	/** Lets go of the conversation component followed since possession. */
	void StopFollowingConversation();

	/** Binds each action of the input config, found by its tag, to the call that owns it. Logs an error without a config. */
	void BindNativeActions(UEnhancedInputComponent& EnhancedInput);
	void BindMovementActions(UEnhancedInputComponent& EnhancedInput);

	/** Sends the use press to placement or farming according to the current item, and turns the farmer to a tile he places on. */
	void BeginUsingItem();

	/** Adds or removes every context in MappingContexts on the local player's Enhanced Input. Without one, does nothing. */
	void AddMappingContexts();
	void RemoveMappingContexts();

	/**
	 * The first key on Device that Action is mapped to in MappingContexts (their default mappings), or an invalid key: a
	 * gamepad key for the gamepad, and for the keyboard a key that is neither a gamepad, touch nor gesture key.
	 */
	FKey FindHintKey(const UInputAction* Action, EVestigeHintDevice Device) const;

	/**
	 * The keys on Device of the actions registered under PreviousTag and NextTag. Returns false when either action has no key there;
	 * its key is then invalid.
	 */
	bool FindHintKeyPair(
		const FGameplayTag& PreviousTag, const FGameplayTag& NextTag, EVestigeHintDevice Device, FKey& OutPrevious, FKey& OutNext) const;

	/** The input config's action for Tag, or nullptr, without logging: hints simply leave it out. */
	const UInputAction* FindActionForHint(const FGameplayTag& Tag) const;

	UEnhancedInputLocalPlayerSubsystem* GetInputSubsystem() const;

	/** How long the move input has been held, in seconds, or the largest float when elapsed time is unavailable. */
	float GetMoveHeldSeconds() const;

	/** Selects the hotbar slot Slot of the inventory on the player state. Does nothing without one. Bound to keys 1 to 9. */
	void SelectHotbarSlot(int32 Slot);

	/**
	 * Selects the next (positive Direction) or previous hotbar slot of the inventory on the player state. Does nothing
	 * without one. Bound to the hotbar's next and previous actions (the mouse wheel and the gamepad shoulders).
	 */
	void StepHotbarSlot(int32 Direction);

	/** Shows the held mesh of the tool in hand, or nothing for the hand or a tool without one. Bound to OnToolChanged. */
	void ShowHeldTool();

	/**
	 * Seconds from a movement press until the farmer walks at full strength. A tap shorter than this moves him a few
	 * centimetres, so a tile next to him can be picked without leaving his own tile, while a held key walks at once.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float MoveRampSeconds = 0.25f;

	/** How far the view must turn after the last movement input before it aims, in degrees, so a glance keeps a tile picked by walking. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true", ClampMin = 0, ClampMax = 90))
	float ViewAimDegrees = 15.f;

	/** The view's yaw when movement or a talk last aimed. Unset until the first view update after it. */
	TOptional<double> ViewYawAtLastAim;

	/** Whether the view has taken the aim over since then. */
	bool bViewAims = false;

	UPROPERTY(VisibleAnywhere, Category = "Farming")
	TObjectPtr<UFarmingComponent> Farming;

	/** The tile the farmer aims at, which movement input and the view steer. */
	UPROPERTY(VisibleAnywhere, Category = "Farming")
	TObjectPtr<UFarmTargetingComponent> Targeting;

	UPROPERTY(VisibleAnywhere, Category = "Farming")
	TObjectPtr<UFarmPlacementComponent> Placement;

	UPROPERTY(VisibleAnywhere, Category = "Interaction")
	TObjectPtr<UVestigeInteractionComponent> Interaction;

	/** Frames the tile the targeting component aims at. */
	UPROPERTY(VisibleAnywhere, Category = "Farming")
	TObjectPtr<UFarmTargetHighlightComponent> TargetHighlight;

	/** The conversation component of the player state while possessed, which the farmer listens to for the start of a talk. */
	TWeakObjectPtr<UVestigeConversationComponent> FollowedConversation;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Attached to the right hand. Move and rotate it in the Blueprint to line up each tool's grip. */
	UPROPERTY(VisibleAnywhere, Category = "Tool")
	TObjectPtr<UStaticMeshComponent> HeldTool;

	/** Walk easing reads elapsed time from the action bound to Move. */
	UPROPERTY(Transient)
	TObjectPtr<const UInputAction> BoundMoveAction = nullptr;

	/**
	 * Which input action each of the farmer's input tags means (DA_InputConfig_Player). Hard-referenced: it is tiny and
	 * needed the moment the pawn is possessed.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UVestigeInputConfig> InputConfig = nullptr;

	/**
	 * The contexts added to the player while this pawn is possessed: moving and looking (IMC_Default, IMC_MouseLook) and
	 * farming (IMC_Farming, above them).
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (AllowPrivateAccess = "true", TitleProperty = "MappingContext"))
	TArray<FVestigeMappingContextAndPriority> MappingContexts;
};
