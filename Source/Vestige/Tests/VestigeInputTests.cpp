// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "CommonInputBaseTypes.h"
#include "CommonInputTypeEnum.h"
#include "Components/ActorTestSpawner.h"
#include "CQTest.h"
#include "EnhancedInputComponent.h"
#include "HAL/IConsoleManager.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "Game/VestigePlayerController.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "Player/VestigeInputConfig.h"
#include "Player/VestigeKeyHints.h"
#include "Player/VestigePlayerCharacter.h"
#include "PlayerMappableKeySettings.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeInputTests
{
	const TCHAR* const ControllerPath = TEXT("/Game/Vestige/Blueprints/BP_PlayerController.BP_PlayerController_C");

	/** The value of an object property of Object that the C++ keeps private, read by reflection as a Blueprint's defaults set it. */
	template <typename T> T* ReadObjectProperty(const UObject* Object, const UClass* Owner, const TCHAR* Name)
	{
		const FObjectProperty* Property = FindFProperty<FObjectProperty>(Owner, Name);
		return Property ? Cast<T>(Property->GetObjectPropertyValue_InContainer(Object)) : nullptr;
	}

	TEST_CLASS(Input, "Vestige")
	{
		FActorTestSpawner Spawner;

		/** The game's character Blueprint, which names the player's input config and mapping contexts. */
		static UClass* LoadFarmerClass()
		{
			return LoadClass<AVestigePlayerCharacter>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
		}

		static const AVestigePlayerCharacter* GetFarmerDefaults()
		{
			const UClass* FarmerClass = LoadFarmerClass();
			return FarmerClass ? FarmerClass->GetDefaultObject<AVestigePlayerCharacter>() : nullptr;
		}

		/** Every mapping of the farmer's contexts, in context order and then mapping order. */
		static TArray<FEnhancedActionKeyMapping> GetFarmerMappings(const AVestigePlayerCharacter& Defaults)
		{
			TArray<FEnhancedActionKeyMapping> Mappings;
			for (const FVestigeMappingContextAndPriority& Entry : Defaults.GetMappingContextsForTests())
			{
				if (Entry.MappingContext)
				{
					Mappings.Append(Entry.MappingContext->GetMappings());
				}
			}
			return Mappings;
		}

		static bool IsKeyboardOrMouseKey(const FKey& Key) { return !Key.IsGamepadKey() && !Key.IsTouch() && !Key.IsGesture(); }

		static bool IsHotbarSlotTag(const FGameplayTag& Tag)
		{
			for (const FNativeGameplayTag* SlotTag : VestigeGameplayTags::Input_HotbarSlots)
			{
				if (SlotTag->GetTag() == Tag)
				{
					return true;
				}
			}
			return false;
		}

		/** The input tags the character binds. */
		static TArray<FGameplayTag> GetBoundTags()
		{
			TArray<FGameplayTag> Tags = {VestigeGameplayTags::Input_Move, VestigeGameplayTags::Input_Look,
				VestigeGameplayTags::Input_MouseLook, VestigeGameplayTags::Input_Jump, VestigeGameplayTags::Input_UseTool,
				VestigeGameplayTags::Input_Interact, VestigeGameplayTags::Input_HotbarNext, VestigeGameplayTags::Input_HotbarPrevious,
				VestigeGameplayTags::Input_Bag, VestigeGameplayTags::Input_StepNext, VestigeGameplayTags::Input_StepPrevious};
			for (const FNativeGameplayTag* SlotTag : VestigeGameplayTags::Input_HotbarSlots)
			{
				Tags.Add(SlotTag->GetTag());
			}
			return Tags;
		}

		static int32 CountBindings(const UEnhancedInputComponent& Input, const UInputAction* Action, ETriggerEvent Event)
		{
			int32 Count = 0;
			for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : Input.GetActionEventBindings())
			{
				if (Binding->GetAction() == Action && Binding->GetTriggerEvent() == Event)
				{
					++Count;
				}
			}
			return Count;
		}

		TEST_METHOD(TheFarmerWalksRelativeToTheCameraAndLooksWithBothDevices)
		{
			struct FVestigeAxisSample : FInputActionInstance
			{
				explicit FVestigeAxisSample(FVector2D Axis)
				{
					TriggerEvent = ETriggerEvent::Triggered;
					Value = FInputActionValue(Axis);
				}
			};

			UClass* FarmerClass = LoadFarmerClass();
			ASSERT_THAT(IsNotNull(FarmerClass));
			AVestigePlayerCharacter& Farmer = Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			// Pawn look input only reaches a local controller. The test world has no game mode to designate one.
			Controller.SetAsLocalPlayerController();
			Controller.Possess(&Farmer);
			Controller.SetControlRotation(FRotator(30, 90, 0));
			UEnhancedInputComponent* Input = NewObject<UEnhancedInputComponent>(&Farmer);
			Farmer.SetupPlayerInputComponentForTests(*Input);
			const UVestigeInputConfig* Config = Farmer.GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Config));
			const FVector2D Axis(0.25, 0.5);
			auto Trigger = [&](const FGameplayTag& Tag)
			{
				const UInputAction* Action = Config->FindNativeInputActionForTag(Tag, true);
				for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : Input->GetActionEventBindings())
				{
					if (Binding->GetAction() == Action && Binding->GetTriggerEvent() == ETriggerEvent::Triggered)
					{
						Binding->Execute(FVestigeAxisSample(Axis));
					}
				}
			};

			Trigger(VestigeGameplayTags::Input_Move);
			ASSERT_THAT(IsTrue(Farmer.GetPendingMovementInputVector().Equals(FVector(-Axis.X, Axis.Y, 0))));

			// Use the controller's enabled input scales, including any pitch inversion.
			Controller.RotationInput = FRotator::ZeroRotator;
			Controller.AddYawInput(Axis.X);
			Controller.AddPitchInput(Axis.Y);
			const FRotator Expected = Controller.RotationInput;
			ASSERT_THAT(IsFalse(Expected.IsNearlyZero()));
			for (const FGameplayTag& Tag : {VestigeGameplayTags::Input_Look.GetTag(), VestigeGameplayTags::Input_MouseLook.GetTag()})
			{
				Controller.RotationInput = FRotator::ZeroRotator;
				Trigger(Tag);
				ASSERT_THAT(AreEqual(Controller.RotationInput, Expected));
			}
		}

		TEST_METHOD(ThePlayerBindsEveryConfigEntry)
		{
			UClass* FarmerClass = LoadFarmerClass();
			ASSERT_THAT(IsNotNull(FarmerClass));
			AVestigePlayerCharacter& Farmer = Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
			const UVestigeInputConfig* Config = Farmer.GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Config));
			for (const FGameplayTag& Tag : GetBoundTags())
			{
				ASSERT_THAT(IsNotNull(Config->FindNativeInputActionForTag(Tag, true)));
			}
			UEnhancedInputComponent* EnhancedInput = NewObject<UEnhancedInputComponent>(&Farmer);

			Farmer.SetupPlayerInputComponentForTests(*EnhancedInput);

			for (const FVestigeInputAction& Entry : Config->GetNativeInputActions())
			{
				const bool bAxis = Entry.InputTag == VestigeGameplayTags::Input_Move || Entry.InputTag == VestigeGameplayTags::Input_Look
					|| Entry.InputTag == VestigeGameplayTags::Input_MouseLook;
				ASSERT_THAT(AreEqual(
					CountBindings(*EnhancedInput, Entry.InputAction, bAxis ? ETriggerEvent::Triggered : ETriggerEvent::Started), 1));
			}
			for (const FGameplayTag& Tag : {VestigeGameplayTags::Input_Jump.GetTag(), VestigeGameplayTags::Input_UseTool.GetTag()})
			{
				ASSERT_THAT(
					AreEqual(CountBindings(*EnhancedInput, Config->FindNativeInputActionForTag(Tag, true), ETriggerEvent::Completed), 1));
			}
			// Only jump and tool use also bind release. Any inherited bindings would run twice.
			ASSERT_THAT(AreEqual(EnhancedInput->GetActionEventBindings().Num(), Config->GetNativeInputActions().Num() + 2));
		}

		TEST_METHOD(EveryFunctionHasAKeyboardAndAGamepadKey)
		{
			const AVestigePlayerCharacter* Defaults = GetFarmerDefaults();
			ASSERT_THAT(IsNotNull(Defaults));
			const UVestigeInputConfig* Config = Defaults->GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Config));
			const TArray<FEnhancedActionKeyMapping> Mappings = GetFarmerMappings(*Defaults);

			for (const FVestigeInputAction& Entry : Config->GetNativeInputActions())
			{
				int32 FirstKeyboard = INDEX_NONE;
				int32 FirstGamepad = INDEX_NONE;
				for (int32 Index = 0; Index < Mappings.Num(); ++Index)
				{
					if (Mappings[Index].Action != Entry.InputAction)
					{
						continue;
					}
					if (IsKeyboardOrMouseKey(Mappings[Index].Key) && FirstKeyboard == INDEX_NONE)
					{
						FirstKeyboard = Index;
					}
					else if (Mappings[Index].Key.IsGamepadKey() && FirstGamepad == INDEX_NONE)
					{
						FirstGamepad = Index;
					}
				}
				// Mouse and stick use separate actions because only the mouse inverts Y here.
				if (Entry.InputTag == VestigeGameplayTags::Input_Look)
				{
					ASSERT_THAT(IsTrue(FirstKeyboard == INDEX_NONE && FirstGamepad != INDEX_NONE));
					continue;
				}
				ASSERT_THAT(IsTrue(FirstKeyboard != INDEX_NONE));
				if (Entry.InputTag == VestigeGameplayTags::Input_MouseLook)
				{
					ASSERT_THAT(IsTrue(FirstGamepad == INDEX_NONE));
					continue;
				}

				// The slot keys are keyboard conveniences: the gamepad reaches the same slots by stepping.
				if (IsHotbarSlotTag(Entry.InputTag))
				{
					continue;
				}
				ASSERT_THAT(IsTrue(FirstGamepad != INDEX_NONE));

				// Keyboard first: Enhanced Input's user settings fill an action's key slots in mapping order.
				ASSERT_THAT(IsTrue(FirstKeyboard < FirstGamepad));
			}
		}

		TEST_METHOD(CharacterMappingsKeepTheirKeysAndDirections)
		{
			const AVestigePlayerCharacter* Defaults = GetFarmerDefaults();
			ASSERT_THAT(IsNotNull(Defaults));
			const UVestigeInputConfig* Config = Defaults->GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Config));
			const auto& Contexts = Defaults->GetMappingContextsForTests();
			ASSERT_THAT(AreEqual(Contexts.Num(), 3));
			for (const FVestigeMappingContextAndPriority& Entry : Contexts)
			{
				ASSERT_THAT(IsNotNull(Entry.MappingContext.Get()));
				ASSERT_THAT(IsTrue(Entry.MappingContext->GetPathName().StartsWith(TEXT("/Game/Vestige/Input/"))));
				ASSERT_THAT(AreEqual(Entry.Priority, Entry.MappingContext->GetName() == TEXT("IMC_Farming") ? 1 : 0));
			}
			const auto Mappings = GetFarmerMappings(*Defaults);
			auto MapsTo = [&](const FKey& Key, const FGameplayTag& Tag, FVector2D Raw, FVector2D Expected)
			{
				const UInputAction* Action = Config->FindNativeInputActionForTag(Tag, true);
				const auto* Mapping = Mappings.FindByPredicate(
					[&](const FEnhancedActionKeyMapping& Candidate)
					{
						return Candidate.Key == Key && Candidate.Action == Action;
					});
				if (!Mapping || !Action)
				{
					return false;
				}
				FInputActionValue Value(Raw);
				for (const UInputModifier* Modifier : Mapping->Modifiers)
				{
					if (!Modifier)
					{
						return false;
					}
					Value = Modifier->ModifyRaw(nullptr, Value, 0.0f);
				}
				return Value.Get<FVector2D>().Equals(Expected, UE_KINDA_SMALL_NUMBER);
			};

			const FVector2D Press(1, 0);
			const FGameplayTag Move = VestigeGameplayTags::Input_Move;
			for (const FKey& Key : {EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom})
			{
				ASSERT_THAT(IsTrue(MapsTo(Key, VestigeGameplayTags::Input_Jump, Press, Press)));
			}
			for (const FKey& Key : {EKeys::W, EKeys::Up})
			{
				ASSERT_THAT(IsTrue(MapsTo(Key, Move, Press, FVector2D(0, 1))));
			}
			for (const FKey& Key : {EKeys::S, EKeys::Down})
			{
				ASSERT_THAT(IsTrue(MapsTo(Key, Move, Press, FVector2D(0, -1))));
			}
			for (const FKey& Key : {EKeys::A, EKeys::Left})
			{
				ASSERT_THAT(IsTrue(MapsTo(Key, Move, Press, FVector2D(-1, 0))));
			}
			for (const FKey& Key : {EKeys::D, EKeys::Right})
			{
				ASSERT_THAT(IsTrue(MapsTo(Key, Move, Press, Press)));
			}
			ASSERT_THAT(IsTrue(MapsTo(EKeys::Mouse2D, VestigeGameplayTags::Input_MouseLook, FVector2D(1, 2), FVector2D(1, -2))));
			ASSERT_THAT(IsTrue(MapsTo(EKeys::Gamepad_Right2D, VestigeGameplayTags::Input_Look, Press, Press)));
			ASSERT_THAT(IsTrue(MapsTo(EKeys::Gamepad_Left2D, Move, Press, Press)));

			// A diagonal of length 0.6 maps halfway from the radial dead zone (0.2) to full tilt.
			const FVector2D Tilt(0.36, 0.48);
			const FVector2D HalfSpeed(0.3, 0.4);
			ASSERT_THAT(IsTrue(MapsTo(EKeys::Gamepad_Left2D, Move, Tilt, HalfSpeed)));
			ASSERT_THAT(IsTrue(MapsTo(EKeys::Gamepad_Right2D, VestigeGameplayTags::Input_Look, Tilt, HalfSpeed)));
		}

		TEST_METHOD(JumpTriggersOnPressAndRelease)
		{
			const AVestigePlayerCharacter* Defaults = GetFarmerDefaults();
			ASSERT_THAT(IsNotNull(Defaults));
			const UVestigeInputConfig* Config = Defaults->GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Config));
			const UInputAction* Jump = Config->FindNativeInputActionForTag(VestigeGameplayTags::Input_Jump, true);
			ASSERT_THAT(IsNotNull(Jump));
			ASSERT_THAT(AreEqual(Jump->Triggers.Num(), 2));
			ASSERT_THAT(IsNotNull(Cast<UInputTriggerPressed>(Jump->Triggers[0].Get())));
			ASSERT_THAT(IsNotNull(Cast<UInputTriggerReleased>(Jump->Triggers[1].Get())));
		}

		TEST_METHOD(NoKeyDoesTwoThings)
		{
			const AVestigePlayerCharacter* Defaults = GetFarmerDefaults();
			ASSERT_THAT(IsNotNull(Defaults));
			ASSERT_THAT(IsTrue(Defaults->GetMappingContextsForTests().Num() == 3));

			TMap<FKey, const UInputAction*> ActionByKey;
			for (const FEnhancedActionKeyMapping& Mapping : GetFarmerMappings(*Defaults))
			{
				const UInputAction** Existing = ActionByKey.Find(Mapping.Key);
				ASSERT_THAT(IsTrue(!Existing || *Existing == Mapping.Action));
				ActionByKey.Add(Mapping.Key, Mapping.Action);
			}
		}

		TEST_METHOD(GamepadKeysHaveShortHintNames)
		{
			ASSERT_THAT(IsTrue(VestigeKeyHints::GetKeyName(EKeys::Gamepad_FaceButton_Left).ToString() == TEXT("X")));
			ASSERT_THAT(IsTrue(VestigeKeyHints::GetKeyName(EKeys::Gamepad_LeftShoulder).ToString() == TEXT("LB")));
			ASSERT_THAT(IsTrue(VestigeKeyHints::GetKeyName(EKeys::E).ToString() == TEXT("E")));

			// A gamepad key without a label of ours keeps the engine's name.
			ASSERT_THAT(IsTrue(VestigeKeyHints::GetKeyName(EKeys::Gamepad_LeftX).EqualTo(EKeys::Gamepad_LeftX.GetDisplayName(false))));
		}

		TEST_METHOD(ThePlatformDefaultsToKeyboardAndMouse)
		{
			// Common Input ignores an input type the platform doesn't support, so without these the hints would be stuck.
			const UCommonInputPlatformSettings* Settings = UCommonInputPlatformSettings::Get();
			ASSERT_THAT(IsNotNull(Settings));
			ASSERT_THAT(IsTrue(Settings->SupportsInputType(ECommonInputType::MouseAndKeyboard)));
			ASSERT_THAT(IsTrue(Settings->SupportsInputType(ECommonInputType::Gamepad)));
			ASSERT_THAT(IsTrue(Settings->GetDefaultInputType() == ECommonInputType::MouseAndKeyboard));
		}

		TEST_METHOD(EveryPawnActionHasAUniqueMappableName)
		{
			const AVestigePlayerCharacter* Defaults = GetFarmerDefaults();
			ASSERT_THAT(IsNotNull(Defaults));
			const UVestigeInputConfig* Config = Defaults->GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Config));

			// The name is the key a saved remap is stored under, so it is the input tag's name and never changes.
			TSet<FName> Names;
			for (const FVestigeInputAction& Entry : Config->GetNativeInputActions())
			{
				ASSERT_THAT(IsNotNull(Entry.InputAction.Get()));
				const UPlayerMappableKeySettings* Settings = Entry.InputAction->GetPlayerMappableKeySettings();
				ASSERT_THAT(IsNotNull(Settings));
				ASSERT_THAT(IsTrue(Settings->Name == Entry.InputTag.GetTagName()));
				ASSERT_THAT(IsFalse(Settings->DisplayName.IsEmpty()));
				ASSERT_THAT(IsFalse(Names.Contains(Settings->Name)));
				Names.Add(Settings->Name);
			}
		}

#if WITH_EDITOR
		TEST_METHOD(ThePlayersConfigValidates)
		{
			const AVestigePlayerCharacter* Defaults = GetFarmerDefaults();
			ASSERT_THAT(IsNotNull(Defaults));
			const UVestigeInputConfig* Config = Defaults->GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Config));
			ASSERT_THAT(AreEqual(Config->GetPathName(), FString(TEXT("/Game/Vestige/Input/DA_InputConfig_Player.DA_InputConfig_Player"))));

			FDataValidationContext Context;
			ASSERT_THAT(IsTrue(Config->IsDataValid(Context) != EDataValidationResult::Invalid));
			ASSERT_THAT(AreEqual(Context.GetNumErrors(), 0u));
		}

		TEST_METHOD(ButtonsAndAxesCannotSwapValueTypes)
		{
			UVestigeInputConfig* Config = NewObject<UVestigeInputConfig>();
			UInputAction* Axis = NewObject<UInputAction>();
			Axis->ValueType = EInputActionValueType::Axis2D;
			Config->SetNativeInputActionsForTests(
				{{Axis, VestigeGameplayTags::Input_Jump}, {NewObject<UInputAction>(), VestigeGameplayTags::Input_Move}});
			FDataValidationContext Context;
			ASSERT_THAT(IsTrue(Config->IsDataValid(Context) == EDataValidationResult::Invalid));
			ASSERT_THAT(AreEqual(Context.GetNumErrors(), 2u));
		}

		TEST_METHOD(AConfigWithADuplicateTagIsInvalid)
		{
			const AVestigePlayerCharacter* Defaults = GetFarmerDefaults();
			ASSERT_THAT(IsNotNull(Defaults));
			const UVestigeInputConfig* Player = Defaults->GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Player));
			const UInputAction* UseTool = Player->FindNativeInputActionForTag(VestigeGameplayTags::Input_UseTool, true);
			const UInputAction* Interact = Player->FindNativeInputActionForTag(VestigeGameplayTags::Input_Interact, true);
			ASSERT_THAT(IsNotNull(UseTool));
			ASSERT_THAT(IsNotNull(Interact));

			UVestigeInputConfig* Config = NewObject<UVestigeInputConfig>();
			Config->SetNativeInputActionsForTests(
				{{UseTool, VestigeGameplayTags::Input_UseTool}, {Interact, VestigeGameplayTags::Input_UseTool}});
			FDataValidationContext Context;

			ASSERT_THAT(IsTrue(Config->IsDataValid(Context) == EDataValidationResult::Invalid));
			ASSERT_THAT(AreEqual(Context.GetNumErrors(), 1u));
		}
#endif

		TEST_METHOD(TheBagHasAKeyOnEachDevice)
		{
			const AVestigePlayerCharacter* Defaults = GetFarmerDefaults();
			ASSERT_THAT(IsNotNull(Defaults));
			const UVestigeInputConfig* Config = Defaults->GetInputConfigForTests();
			ASSERT_THAT(IsNotNull(Config));
			const UInputAction* BagAction = Config->FindNativeInputActionForTag(VestigeGameplayTags::Input_Bag, true);
			ASSERT_THAT(IsNotNull(BagAction));

			TSet<FKey> Keys;
			for (const FEnhancedActionKeyMapping& Mapping : GetFarmerMappings(*Defaults))
			{
				if (Mapping.Action == BagAction)
				{
					Keys.Add(Mapping.Key);
				}
			}

			ASSERT_THAT(IsTrue(Keys.Contains(EKeys::Tab)));
			ASSERT_THAT(IsTrue(Keys.Contains(EKeys::Gamepad_FaceButton_Top)));
		}

		/** The player controller's defaults, which name the menu key's config and context. */
		static const AVestigePlayerController* GetControllerDefaults()
		{
			const UClass* ControllerClass = LoadClass<AVestigePlayerController>(nullptr, ControllerPath);
			return ControllerClass ? ControllerClass->GetDefaultObject<AVestigePlayerController>() : nullptr;
		}

		TEST_METHOD(TheControllerNamesTheMenuKeyAndItsContext)
		{
			const AVestigePlayerController* Defaults = GetControllerDefaults();
			ASSERT_THAT(IsNotNull(Defaults));
			const UVestigeInputConfig* Config =
				ReadObjectProperty<UVestigeInputConfig>(Defaults, AVestigePlayerController::StaticClass(), TEXT("InputConfig"));
			const UInputMappingContext* Context =
				ReadObjectProperty<UInputMappingContext>(Defaults, AVestigePlayerController::StaticClass(), TEXT("MenuMappingContext"));
			ASSERT_THAT(IsNotNull(Config));
			ASSERT_THAT(IsNotNull(Context));
			ASSERT_THAT(AreEqual(Config->GetPathName(), FString(TEXT("/Game/Vestige/Input/DA_InputConfig_Menu.DA_InputConfig_Menu"))));
			ASSERT_THAT(AreEqual(Context->GetPathName(), FString(TEXT("/Game/Vestige/Input/IMC_Menu.IMC_Menu"))));

			// Escape and the pad's Menu button, the keyboard first (the user settings fill the key slots in mapping order).
			const UInputAction* SettingsAction = Config->FindNativeInputActionForTag(VestigeGameplayTags::Input_Settings, true);
			ASSERT_THAT(IsNotNull(SettingsAction));
			TArray<FKey> Keys;
			for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
			{
				if (Mapping.Action == SettingsAction)
				{
					Keys.Add(Mapping.Key);
				}
			}
			ASSERT_THAT(IsTrue(Keys.Num() == 2));
			ASSERT_THAT(IsTrue(Keys[0] == EKeys::Escape));
			ASSERT_THAT(IsTrue(Keys[1] == EKeys::Gamepad_Special_Right));
		}

		TEST_METHOD(TheMenuActionsAreMappableUnderTheirTags)
		{
			const UInputAction* Settings = LoadObject<UInputAction>(nullptr, TEXT("/Game/Vestige/Input/IA_Settings.IA_Settings"));
			const UInputAction* Back = LoadObject<UInputAction>(nullptr, TEXT("/Game/Vestige/Input/IA_SettingsBack.IA_SettingsBack"));
			ASSERT_THAT(IsNotNull(Settings));
			ASSERT_THAT(IsNotNull(Back));

			// The name is the key a saved remap is stored under, so it is the input tag's name and never changes.
			const UPlayerMappableKeySettings* SettingsKeys = Settings->GetPlayerMappableKeySettings();
			const UPlayerMappableKeySettings* BackKeys = Back->GetPlayerMappableKeySettings();
			ASSERT_THAT(IsNotNull(SettingsKeys));
			ASSERT_THAT(IsNotNull(BackKeys));
			ASSERT_THAT(IsTrue(SettingsKeys->Name == VestigeGameplayTags::Input_Settings.GetTag().GetTagName()));
			ASSERT_THAT(IsTrue(BackKeys->Name == VestigeGameplayTags::Input_SettingsBack.GetTag().GetTagName()));
			ASSERT_THAT(IsFalse(SettingsKeys->DisplayName.IsEmpty()));
			ASSERT_THAT(IsFalse(BackKeys->DisplayName.IsEmpty()));
		}

		TEST_METHOD(NoKeyDoesTwoThingsWithTheMenuContext)
		{
			const AVestigePlayerCharacter* Defaults = GetFarmerDefaults();
			const AVestigePlayerController* ControllerDefaults = GetControllerDefaults();
			ASSERT_THAT(IsNotNull(Defaults));
			ASSERT_THAT(IsNotNull(ControllerDefaults));
			const UInputMappingContext* Menu = ReadObjectProperty<UInputMappingContext>(
				ControllerDefaults, AVestigePlayerController::StaticClass(), TEXT("MenuMappingContext"));
			ASSERT_THAT(IsNotNull(Menu));

			// The pawn's contexts and the menu's are all in force during play: a shared key would trigger both actions.
			TMap<FKey, const UInputAction*> ActionByKey;
			TArray<FEnhancedActionKeyMapping> Mappings = GetFarmerMappings(*Defaults);
			Mappings.Append(Menu->GetMappings());
			for (const FEnhancedActionKeyMapping& Mapping : Mappings)
			{
				const UInputAction** Existing = ActionByKey.Find(Mapping.Key);
				ASSERT_THAT(IsTrue(!Existing || *Existing == Mapping.Action, *Mapping.Key.ToString()));
				ActionByKey.Add(Mapping.Key, Mapping.Action);
			}
		}
	};
}

#endif
