// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Player/VestigePlayerCharacter.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Camera/CameraComponent.h"
#include "Characters/VestigeConversationComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Content/VestigeItemData.h"
#include "Content/VestigeToolData.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "Farming/FarmingComponent.h"
#include "Farming/FarmPlacementComponent.h"
#include "Farming/FarmTargetHighlightComponent.h"
#include "Farming/FarmTargetingComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Player/VestigeCharacterMovementComponent.h"
#include "Player/VestigeInputConfig.h"
#include "Player/VestigeInputLog.h"
#include "Player/VestigePlayerState.h"

#define LOCTEXT_NAMESPACE "VestigePlayerCharacter"

namespace FarmerInput
{
	/** The direction StepHotbarSlot takes for the hotbar's next and previous actions. */
	constexpr int32 NextSlot = 1;
	constexpr int32 PreviousSlot = -1;

	/** The direction StepFocus takes for the next and previous offer. */
	constexpr int32 NextOffer = 1;
	constexpr int32 PreviousOffer = -1;
}

namespace FarmerDefaults
{
	constexpr float CapsuleRadius = 42.f;
	constexpr float CapsuleHalfHeight = 96.f;
	constexpr float CameraDistance = 400.f;
}

namespace FarmerMesh
{
	/** The right hand bone on the UE5 mannequin skeleton. */
	const FName HandSocket(TEXT("hand_r"));
}

AVestigePlayerCharacter::AVestigePlayerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UVestigeCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	GetCapsuleComponent()->InitCapsuleSize(FarmerDefaults::CapsuleRadius, FarmerDefaults::CapsuleHalfHeight);
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent& Walk = *GetCharacterMovement();
	Walk.bOrientRotationToMovement = true;
	Walk.RotationRate = FRotator(0.f, VestigeMovement::TurnDegreesPerSecond, 0.f);
	Walk.MaxWalkSpeed = 500.f;
	Walk.MinAnalogWalkSpeed = 20.f;
	Walk.BrakingDecelerationWalking = 2000.f;
	Walk.AirControl = 0.35f;
	Walk.JumpZVelocity = 500.f;
	Walk.BrakingDecelerationFalling = 1500.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->TargetArmLength = FarmerDefaults::CameraDistance;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	Farming = CreateDefaultSubobject<UFarmingComponent>(TEXT("Farming"));
	Targeting = CreateDefaultSubobject<UFarmTargetingComponent>(TEXT("Targeting"));
	Placement = CreateDefaultSubobject<UFarmPlacementComponent>(TEXT("Placement"));
	Interaction = CreateDefaultSubobject<UVestigeInteractionComponent>(TEXT("Interaction"));
	TargetHighlight = CreateDefaultSubobject<UFarmTargetHighlightComponent>(TEXT("TargetHighlight"));
	TargetHighlight->SetupAttachment(GetRootComponent());

	HeldTool = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeldTool"));
	HeldTool->SetupAttachment(GetMesh(), FarmerMesh::HandSocket);
	HeldTool->SetMobility(EComponentMobility::Movable);
	HeldTool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeldTool->SetGenerateOverlapEvents(false);
	HeldTool->SetCastShadow(false);
	// The tool moves with the hand, so Unreal would update its global distance field for it every frame.
	HeldTool->bAffectDistanceFieldLighting = false;
}

UAbilitySystemComponent* AVestigePlayerCharacter::GetAbilitySystemComponent() const
{
	const AVestigePlayerState* VestigePlayerState = GetPlayerState<AVestigePlayerState>();
	return VestigePlayerState ? VestigePlayerState->GetAbilitySystemComponent() : nullptr;
}

void AVestigePlayerCharacter::FaceRotation(FRotator NewControlRotation, float DeltaTime)
{
	Super::FaceRotation(NewControlRotation, DeltaTime);

	// Not NewControlRotation: the movement component also calls this with the pawn's own rotation, on a turning base.
	if (GetController())
	{
		AimWithView(GetControlRotation().Yaw);
	}
}

void AVestigePlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Follow the component's tool so the hand also updates when a save is loaded or a slot is picked.
	Farming->OnToolChanged.AddUObject(this, &AVestigePlayerCharacter::ShowHeldTool);
	ShowHeldTool();

	// What the farmer means to use is what he aims at, not where his body points while he walks.
	Interaction->FacingDirection.BindUObject(Targeting.Get(), &UFarmTargetingComponent::GetAimDirection);

	// Looking moves only the aim; the farmer turns to it when he acts.
	Farming->OnToolUseStarted.AddUObject(this, &AVestigePlayerCharacter::TurnToTile);
	Interaction->OnInteracting.AddUObject(this, &AVestigePlayerCharacter::TurnToAim);

	// Holding the use key slows the walk, which belongs to the movement component.
	if (UVestigeCharacterMovementComponent* Movement = GetCharacterMovement<UVestigeCharacterMovementComponent>())
	{
		Farming->OnToolUseHeldChanged.AddUObject(Movement, &UVestigeCharacterMovementComponent::SetToolUseHeld);
	}
}

void AVestigePlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Farming->OnToolChanged.RemoveAll(this);
	Farming->OnToolUseStarted.RemoveAll(this);
	Interaction->OnInteracting.RemoveAll(this);
	Interaction->FacingDirection.Unbind();
	Farming->OnToolUseHeldChanged.RemoveAll(GetCharacterMovement());
	StopFollowingConversation();
	Super::EndPlay(EndPlayReason);
}

void AVestigePlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		BindNativeActions(*EnhancedInput);
	}
	AddMappingContexts();
}

void AVestigePlayerCharacter::BindMovementActions(UEnhancedInputComponent& EnhancedInput)
{
	if (const UInputAction* JumpInput = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_Jump, true))
	{
		EnhancedInput.BindAction(JumpInput, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInput.BindAction(JumpInput, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
	BoundMoveAction = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_Move, true);
	if (BoundMoveAction)
	{
		EnhancedInput.BindAction(BoundMoveAction, ETriggerEvent::Triggered, this, &AVestigePlayerCharacter::Move);
	}
	if (const UInputAction* MouseLookInput = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_MouseLook, true))
	{
		EnhancedInput.BindAction(MouseLookInput, ETriggerEvent::Triggered, this, &AVestigePlayerCharacter::Look);
	}
	if (const UInputAction* LookInput = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_Look, true))
	{
		EnhancedInput.BindAction(LookInput, ETriggerEvent::Triggered, this, &AVestigePlayerCharacter::Look);
	}
}

void AVestigePlayerCharacter::BindNativeActions(UEnhancedInputComponent& EnhancedInput)
{
	if (!InputConfig)
	{
		VESTIGE_LOG(this, LogVestigeInput, Error, "No Input Config is set, so no player actions are bound.");
		return;
	}

	BindMovementActions(EnhancedInput);

	// A placeable uses one press; farm tools can keep working along a row while the key is held.
	if (const UInputAction* UseToolAction = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_UseTool, true))
	{
		EnhancedInput.BindAction(UseToolAction, ETriggerEvent::Started, this, &AVestigePlayerCharacter::BeginUsingItem);
		EnhancedInput.BindAction(UseToolAction, ETriggerEvent::Completed, Farming.Get(), &UFarmingComponent::StopUsingTool);
	}
	if (const UInputAction* InteractAction = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_Interact, true))
	{
		EnhancedInput.BindAction(InteractAction, ETriggerEvent::Started, Interaction.Get(), &UVestigeInteractionComponent::Interact);
	}
	if (const UInputAction* StepNextAction = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_StepNext, true))
	{
		EnhancedInput.BindAction(
			StepNextAction, ETriggerEvent::Started, Interaction.Get(), &UVestigeInteractionComponent::StepFocus, FarmerInput::NextOffer);
	}
	if (const UInputAction* StepPreviousAction = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_StepPrevious, true))
	{
		EnhancedInput.BindAction(StepPreviousAction, ETriggerEvent::Started, Interaction.Get(), &UVestigeInteractionComponent::StepFocus,
			FarmerInput::PreviousOffer);
	}
	for (int32 Slot = 0; Slot < static_cast<int32>(UE_ARRAY_COUNT(VestigeGameplayTags::Input_HotbarSlots)); ++Slot)
	{
		if (const UInputAction* SlotAction = InputConfig->FindNativeInputActionForTag(*VestigeGameplayTags::Input_HotbarSlots[Slot], true))
		{
			EnhancedInput.BindAction(SlotAction, ETriggerEvent::Started, this, &AVestigePlayerCharacter::SelectHotbarSlot, Slot);
		}
	}

	if (const UInputAction* BagAction = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_Bag, true))
	{
		EnhancedInput.BindAction(BagAction, ETriggerEvent::Started, this, &AVestigePlayerCharacter::RequestBag);
	}

	// One wheel notch is one press; several notches in one frame are one step.
	if (const UInputAction* NextAction = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_HotbarNext, true))
	{
		EnhancedInput.BindAction(NextAction, ETriggerEvent::Started, this, &AVestigePlayerCharacter::StepHotbarSlot, FarmerInput::NextSlot);
	}
	if (const UInputAction* PreviousAction = InputConfig->FindNativeInputActionForTag(VestigeGameplayTags::Input_HotbarPrevious, true))
	{
		EnhancedInput.BindAction(
			PreviousAction, ETriggerEvent::Started, this, &AVestigePlayerCharacter::StepHotbarSlot, FarmerInput::PreviousSlot);
	}
}

void AVestigePlayerCharacter::BeginUsingItem()
{
	if (!Placement->UsePlaceableInHand())
	{
		// A tool's use turns the farmer when its swing starts.
		Farming->StartUsingTool();
		return;
	}
	if (Targeting->GetTargetTile())
	{
		TurnToAim();
	}
}

void AVestigePlayerCharacter::AddMappingContexts()
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = GetInputSubsystem();
	if (!Subsystem)
	{
		return;
	}

	// Registered with the player's Enhanced Input user settings, so remapped keys apply once rebinding is built. A context
	// already applied isn't added twice, it only takes the new priority.
	FModifyContextOptions Options;
	Options.bNotifyUserSettings = true;
	for (const FVestigeMappingContextAndPriority& Entry : MappingContexts)
	{
		if (Entry.MappingContext)
		{
			Subsystem->AddMappingContext(Entry.MappingContext, Entry.Priority, Options);
		}
	}
}

void AVestigePlayerCharacter::RemoveMappingContexts()
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = GetInputSubsystem();
	if (!Subsystem)
	{
		return;
	}

	// Default options, so the contexts stay registered with the user settings for the next possession.
	for (const FVestigeMappingContextAndPriority& Entry : MappingContexts)
	{
		if (Entry.MappingContext)
		{
			Subsystem->RemoveMappingContext(Entry.MappingContext);
		}
	}
}

void AVestigePlayerCharacter::UnPossessed()
{
	// The input component, and the use key's release binding with it, goes in Super, so a held key is released first.
	Farming->StopUsingTool();

	// Removed while the old controller is still known, so a later possession doesn't stack a second copy.
	RemoveMappingContexts();
	StopFollowingConversation();
	Super::UnPossessed();
}

void AVestigePlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// The controller sets the view to the farmer's own rotation after this, which isn't the player looking.
	StopAimingWithView();

	// The player state is set by now. It outlives this body, so the farmer lets go of it when the body goes.
	StopFollowingConversation();
	FollowedConversation = UVestigeConversationComponent::Find(this);
	if (UVestigeConversationComponent* Talk = FollowedConversation.Get())
	{
		Talk->OnConversationStarted.AddUObject(this, &AVestigePlayerCharacter::FaceSpeaker);
	}
}

void AVestigePlayerCharacter::StopFollowingConversation()
{
	if (UVestigeConversationComponent* Talk = FollowedConversation.Get())
	{
		Talk->OnConversationStarted.RemoveAll(this);
	}
	FollowedConversation.Reset();
}

void AVestigePlayerCharacter::FaceSpeaker()
{
	const UVestigeConversationComponent* Talk = FollowedConversation.Get();
	const AActor* Speaker = Talk ? Talk->GetSpeakerActor() : nullptr;
	if (!Speaker)
	{
		return;
	}
	FaceDirection((Speaker->GetActorLocation() - GetActorLocation()) * FVector(1.0, 1.0, 0.0));
}

void AVestigePlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void AVestigePlayerCharacter::Move(const FInputActionValue& Value)
{
	const AController* CurrentController = GetController();
	if (!CurrentController)
	{
		return;
	}

	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotationMatrix YawRotation(FRotator(0.f, CurrentController->GetControlRotation().Yaw, 0.f));
	const FVector MoveDirection = YawRotation.GetUnitAxis(EAxis::X) * Axis.Y + YawRotation.GetUnitAxis(EAxis::Y) * Axis.X;
	FaceDirection(MoveDirection);

	const float InputScale = GetMoveInputScale(GetMoveHeldSeconds(), MoveRampSeconds);
	AddMovementInput(MoveDirection, InputScale);
}

void AVestigePlayerCharacter::FaceDirection(const FVector& WorldDirection)
{
	Targeting->AimAt(WorldDirection);
	TurnToAim();
	StopAimingWithView();
}

void AVestigePlayerCharacter::AimWithView(double ViewYaw)
{
	if (!ViewYawAtLastAim)
	{
		ViewYawAtLastAim = ViewYaw;
		return;
	}

	// While the use key is held a new target would be worked at once, so looking round would till or sow tiles by accident.
	const bool bTurned = bViewAims || FMath::Abs(FMath::FindDeltaAngleDegrees(*ViewYawAtLastAim, ViewYaw)) >= ViewAimDegrees;
	if (!bTurned || Farming->IsToolUseHeld())
	{
		return;
	}
	bViewAims = true;
	if (!Targeting->AimAtView(FRotator(0.0, ViewYaw, 0.0).Vector()))
	{
		return;
	}

	// Now rather than at the next scan, so the outline and the prompt follow the view.
	Interaction->Scan();
}

void AVestigePlayerCharacter::StopAimingWithView()
{
	bViewAims = false;
	ViewYawAtLastAim.Reset();
}

void AVestigePlayerCharacter::TurnToAim()
{
	if (UVestigeCharacterMovementComponent* Movement = GetCharacterMovement<UVestigeCharacterMovementComponent>())
	{
		Movement->SetIdleFacing(Targeting->GetAimDirection());
	}
}

void AVestigePlayerCharacter::TurnToTile(const FIntPoint& Tile)
{
	const FVector Direction = Targeting->GetDirectionToNeighbour(Tile);
	UVestigeCharacterMovementComponent* Movement = GetCharacterMovement<UVestigeCharacterMovementComponent>();
	if (Movement && !Direction.IsZero())
	{
		Movement->SetIdleFacing(Direction);
	}
}

float AVestigePlayerCharacter::GetMoveInputScale(float HeldSeconds, float RampSeconds)
{
	// Compared before dividing, so the endless hold of on-screen controls (TNumericLimits<float>::Max()) can't overflow.
	if (RampSeconds <= 0.f || HeldSeconds >= RampSeconds)
	{
		return 1.f;
	}
	return FMath::Max(HeldSeconds / RampSeconds, 0.f);
}

float AVestigePlayerCharacter::GetMoveHeldSeconds() const
{
	// Enhanced Input times every action from the moment it starts, and starts again on each press, so the ramp is read here
	// instead of from a modifier on IA_Move. This keeps the ramp independent of the mapping and
	// works the same for keys and the gamepad stick.
	const UEnhancedInputLocalPlayerSubsystem* Subsystem = GetInputSubsystem();
	const UEnhancedPlayerInput* PlayerInput = Subsystem ? Subsystem->GetPlayerInput() : nullptr;
	const FInputActionInstance* MoveInstance =
		PlayerInput && BoundMoveAction ? PlayerInput->FindActionInstanceData(BoundMoveAction) : nullptr;

	// Use full strength if the action has no timing data.
	return MoveInstance ? MoveInstance->GetElapsedTime() : TNumericLimits<float>::Max();
}

UEnhancedInputLocalPlayerSubsystem* AVestigePlayerCharacter::GetInputSubsystem() const
{
	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	return PlayerController ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()) : nullptr;
}

TArray<FText> AVestigePlayerCharacter::GetHotbarSlotKeys(EVestigeHintDevice Device) const
{
	TArray<FText> Keys;
	Keys.Reserve(UE_ARRAY_COUNT(VestigeGameplayTags::Input_HotbarSlots));
	for (const FNativeGameplayTag* SlotTag : VestigeGameplayTags::Input_HotbarSlots)
	{
		// The gamepad steps through the hotbar and has no key for a slot.
		const FKey Key = Device == EVestigeHintDevice::Gamepad ? FKey() : FindHintKey(FindActionForHint(*SlotTag), Device);
		Keys.Add(Key.IsValid() ? VestigeKeyHints::GetKeyName(Key) : FText::GetEmpty());
	}
	return Keys;
}

bool AVestigePlayerCharacter::GetHotbarStepKeys(EVestigeHintDevice Device, FText& OutPrevious, FText& OutNext) const
{
	OutPrevious = FText::GetEmpty();
	OutNext = FText::GetEmpty();
	FKey PreviousKey;
	FKey NextKey;
	if (!FindHintKeyPair(VestigeGameplayTags::Input_HotbarPrevious, VestigeGameplayTags::Input_HotbarNext, Device, PreviousKey, NextKey))
	{
		return false;
	}
	OutPrevious = VestigeKeyHints::GetKeyName(PreviousKey);
	OutNext = VestigeKeyHints::GetKeyName(NextKey);
	return true;
}

FText AVestigePlayerCharacter::GetStepKeys(EVestigeHintDevice Device) const
{
	FKey PreviousKey;
	FKey NextKey;
	return FindHintKeyPair(VestigeGameplayTags::Input_StepPrevious, VestigeGameplayTags::Input_StepNext, Device, PreviousKey, NextKey)
		? VestigeKeyHints::GetKeyPairName(PreviousKey, NextKey)
		: FText::GetEmpty();
}

FText AVestigePlayerCharacter::GetBagKey(EVestigeHintDevice Device) const
{
	return GetActionKey(VestigeGameplayTags::Input_Bag, Device);
}

bool AVestigePlayerCharacter::HasUseForItemInHand() const
{
	// The same routing as BeginUsingItem: placement first, then the tool.
	return Placement->HasPlaceableInHand() || Farming->GetCurrentTool() != nullptr;
}

void AVestigePlayerCharacter::RequestBag()
{
	// A talk owns the keys and the clock: the bag waits for it to end.
	const UVestigeConversationComponent* Talk = UVestigeConversationComponent::Find(this);
	if (Talk && Talk->IsInConversation())
	{
		return;
	}

	// The use key is still down when the bag opens, and the screen takes its release, so the use is let go here.
	Farming->StopUsingTool();
	OnBagRequested.Broadcast();
}

void AVestigePlayerCharacter::SelectHotbarSlot(int32 Slot)
{
	const AVestigePlayerState* VestigePlayerState = GetPlayerState<AVestigePlayerState>();
	if (UVestigeInventoryComponent* Inventory = VestigePlayerState ? VestigePlayerState->GetInventory() : nullptr)
	{
		Inventory->SelectHotbarSlot(Slot);
	}
}

void AVestigePlayerCharacter::StepHotbarSlot(int32 Direction)
{
	const AVestigePlayerState* VestigePlayerState = GetPlayerState<AVestigePlayerState>();
	if (UVestigeInventoryComponent* Inventory = VestigePlayerState ? VestigePlayerState->GetInventory() : nullptr)
	{
		Inventory->StepHotbarSlot(Direction);
	}
}

FText AVestigePlayerCharacter::GetActionKey(const FGameplayTag& InputTag, EVestigeHintDevice Device) const
{
	const FKey Key = FindHintKey(FindActionForHint(InputTag), Device);
	return Key.IsValid() ? VestigeKeyHints::GetKeyName(Key) : FText::GetEmpty();
}

FText AVestigePlayerCharacter::GetInteractKey(EVestigeHintDevice Device) const
{
	return GetActionKey(VestigeGameplayTags::Input_Interact, Device);
}

const UInputAction* AVestigePlayerCharacter::FindActionForHint(const FGameplayTag& Tag) const
{
	return InputConfig ? InputConfig->FindNativeInputActionForTag(Tag, false) : nullptr;
}

bool AVestigePlayerCharacter::FindHintKeyPair(
	const FGameplayTag& PreviousTag, const FGameplayTag& NextTag, EVestigeHintDevice Device, FKey& OutPrevious, FKey& OutNext) const
{
	OutPrevious = FindHintKey(FindActionForHint(PreviousTag), Device);
	OutNext = FindHintKey(FindActionForHint(NextTag), Device);
	return OutPrevious.IsValid() && OutNext.IsValid();
}

FKey AVestigePlayerCharacter::FindHintKey(const UInputAction* Action, EVestigeHintDevice Device) const
{
	// The assets' default mappings are right while keys can't be rebound. With rebinding, this asks Enhanced Input for the
	// player's current key instead (Roadmap.md, the settings item).
	if (!Action)
	{
		return EKeys::Invalid;
	}
	for (const FVestigeMappingContextAndPriority& Entry : MappingContexts)
	{
		const FKey Key = Entry.MappingContext ? VestigeKeyHints::FindHintKey(*Entry.MappingContext, *Action, Device) : EKeys::Invalid;
		if (Key.IsValid())
		{
			return Key;
		}
	}
	return EKeys::Invalid;
}

void AVestigePlayerCharacter::ShowHeldTool()
{
	// Read now rather than passed, since a nested change may reach this handler out of order.
	const UVestigeToolData* Tool = Farming->GetCurrentTool();
	HeldTool->SetStaticMesh(Tool ? Tool->GetHeldMesh() : nullptr);
}

#if WITH_DEV_AUTOMATION_TESTS
UStaticMesh* AVestigePlayerCharacter::GetHeldToolMeshForTests() const
{
	return HeldTool->GetStaticMesh();
}

void AVestigePlayerCharacter::SetupPlayerInputComponentForTests(UInputComponent& TestInputComponent)
{
	SetupPlayerInputComponent(&TestInputComponent);
}
#endif

#undef LOCTEXT_NAMESPACE
