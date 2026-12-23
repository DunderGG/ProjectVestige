// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

// Real Play in Editor sessions. The game target builds without this file.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/UserInterfaceSettings.h"
#include "Engine/World.h"
#include "EnhancedActionKeyMapping.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "InputModifiers.h"
#include "Player/VestigeInputConfig.h"
#include "Player/VestigePlayerCharacter.h"
#include "Tests/AutomationCommon.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace VestigePlayInEditorTests
{
	/** The first player controller of the running Play in Editor session, or nullptr when none runs or it has no local player yet. */
	APlayerController* FindPlayController()
	{
		if (!GEngine)
		{
			return nullptr;
		}
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::PIE && Context.World())
			{
				APlayerController* Controller = Context.World()->GetFirstPlayerController();
				return Controller && Controller->GetLocalPlayer() ? Controller : nullptr;
			}
		}
		return nullptr;
	}

	/** True while any Play in Editor world context exists, including one still starting or ending. */
	bool HasPlayWorld()
	{
		if (!GEngine)
		{
			return false;
		}
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::PIE)
			{
				return true;
			}
		}
		return false;
	}

	/** Close the play window the way a player does: the viewport closes and the editor ends the session. */
	void RequestEndOfPlay()
	{
		if (APlayerController* Controller = FindPlayController())
		{
			Controller->ConsoleCommand(TEXT("Exit"), true);
		}
	}

	/**
	 * Ends a session still running, waits for it, then calls OnEnded. Unlike the command builder's steps it runs after a failed
	 * test too, and it comes before the test object is released, so the window place the end of play saves is put back after it.
	 */
	class FEndPlayThenCommand : public IAutomationLatentCommand
	{
	public:
		explicit FEndPlayThenCommand(TFunction<void()> InOnEnded)
			: OnEnded(MoveTemp(InOnEnded)), EndTime(FPlatformTime::Seconds() + TimeoutSeconds)
		{
		}

		virtual bool Update() override
		{
			if (HasPlayWorld())
			{
				if (!bEndRequested && FindPlayController())
				{
					RequestEndOfPlay();
					bEndRequested = true;
				}
				if (FPlatformTime::Seconds() < EndTime)
				{
					return false;
				}
				if (FAutomationTestBase* CurrentTest = FAutomationTestFramework::Get().GetCurrentTest())
				{
					CurrentTest->AddError(TEXT("Play in Editor was still running when the test ended."));
				}
			}
			OnEnded();
			return true;
		}

	private:
		static constexpr double TimeoutSeconds = 60.0;

		TFunction<void()> OnEnded;
		double EndTime;
		bool bEndRequested = false;
	};

	/** Play in Editor tests using the farm's real player and input setup. */
	TEST_CLASS_WITH_FLAGS(PlayInEditor, "Vestige", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	{
		float ExpectedScale = 1.f;
		float EditorScale = 1.f;
		float OriginalScale = 1.f;
		float ScaleWhenPlayStarted = 0.f;
		bool bScaleChanged = false;
		bool bPlayStarted = false;
		bool bOriginalSound = true;
		FDelegateHandle PlayStartedHandle;
		UObject* PlayDefaults = nullptr;
		TStrongObjectPtr<UObject> PlayBackup;

		/** The editor saves its play window's place when play ends, so the test puts the preferences back. */
		void RestorePlayPreferences()
		{
			if (!PlayDefaults || !PlayBackup.IsValid())
			{
				return;
			}
			for (TFieldIterator<FProperty> It(PlayDefaults->GetClass()); It; ++It)
			{
				if (It->HasAnyPropertyFlags(CPF_Config))
				{
					It->CopyCompleteValue_InContainer(PlayDefaults, PlayBackup.Get());
				}
			}
			PlayDefaults->SaveConfig();
			PlayBackup.Reset();
		}

		const FBoolProperty* FindSoundProperty() const
		{
			return PlayDefaults ? FindFProperty<FBoolProperty>(PlayDefaults->GetClass(), TEXT("EnableGameSound")) : nullptr;
		}

		void SetPlaySound(bool bEnabled)
		{
			if (const FBoolProperty* Property = FindSoundProperty())
			{
				Property->SetPropertyValue_InContainer(PlayDefaults, bEnabled);
			}
		}

		BEFORE_EACH()
		{
			const UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
			ASSERT_THAT(IsNotNull(Settings));
			ExpectedScale = Settings->GetUIScalePercent() / 100.f;

			UUserInterfaceSettings* InterfaceSettings = GetMutableDefault<UUserInterfaceSettings>();
			OriginalScale = InterfaceSettings->ApplicationScale;
			EditorScale = ExpectedScale + 0.5f;
			InterfaceSettings->ApplicationScale = EditorScale;
			bScaleChanged = true;

			UClass* PlaySettingsClass = FindObject<UClass>(nullptr, TEXT("/Script/UnrealEd.LevelEditorPlaySettings"));
			ASSERT_THAT(IsNotNull(PlaySettingsClass));
			PlayDefaults = PlaySettingsClass->GetDefaultObject();
			PlayBackup.Reset(NewObject<UObject>(GetTransientPackage(), PlaySettingsClass));
			if (const FBoolProperty* SoundProperty = FindSoundProperty())
			{
				bOriginalSound = SoundProperty->GetPropertyValue_InContainer(PlayDefaults);
			}
			SetPlaySound(false);

			PlayStartedHandle = FWorldDelegates::OnPIEStarted.AddLambda(
				[this](UGameInstance*)
				{
					bPlayStarted = true;
					ScaleWhenPlayStarted = GetDefault<UUserInterfaceSettings>()->ApplicationScale;
				});

			AutomationOpenMap(TEXT("/Game/Maps/L_Farm"));
		}

		AFTER_EACH()
		{
			FWorldDelegates::OnPIEStarted.Remove(PlayStartedHandle);
			PlayStartedHandle.Reset();
			// The builder's steps are skipped once the test has failed, so this raw command is added instead: it must always run,
			// and only after the session has ended, since the end of play saves the window place.
			AddCommand(MakeShared<FEndPlayThenCommand>(
				[this]()
				{
					RestorePlayPreferences();
					if (bScaleChanged)
					{
						GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = OriginalScale;
						bScaleChanged = false;
					}
				}));
		}

		TEST_METHOD(TheSessionUsesThePlayersUIScaleAndGivesTheEditorsBack)
		{
			TestCommandBuilder
				.Until(
					TEXT("Play in Editor is running with a player"),
					[]()
					{
						return FindPlayController() != nullptr;
					},
					FTimespan::FromSeconds(120.0))
				.Then(
					[this]()
					{
						// Back on the class default before the end of play saves it, so the muted value is never written.
						SetPlaySound(bOriginalSound);
						RequestEndOfPlay();
					})
				.Until(
					TEXT("Play in Editor has ended"),
					[]()
					{
						return !HasPlayWorld();
					},
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(bPlayStarted));
						ASSERT_THAT(IsNear(ExpectedScale, ScaleWhenPlayStarted, 0.001f));
						ASSERT_THAT(IsNear(EditorScale, GetDefault<UUserInterfaceSettings>()->ApplicationScale, 0.001f));
					});
		}

		TEST_METHOD(EachMovementKeyKeepsItsDirectionAfterEnhancedInputRebuildsTheMappings)
		{
			TestCommandBuilder
				.Until(
					TEXT("Play in Editor has rebuilt the farmer's input mappings"),
					[]()
					{
						const APlayerController* Controller = FindPlayController();
						const UEnhancedPlayerInput* Input = Controller ? Cast<UEnhancedPlayerInput>(Controller->PlayerInput) : nullptr;
						return Input && Controller->GetPawn() && !Input->GetEnhancedActionMappingsView().IsEmpty();
					},
					FTimespan::FromSeconds(120.0))
				.Then(
					[this]()
					{
						SetPlaySound(bOriginalSound);
						const APlayerController* Controller = FindPlayController();
						const auto* Farmer = Cast<AVestigePlayerCharacter>(Controller->GetPawn());
						ASSERT_THAT(IsNotNull(Farmer));
						const UVestigeInputConfig* Config = Farmer->GetInputConfigForTests();
						ASSERT_THAT(IsNotNull(Config));
						const UInputAction* Move = Config->FindNativeInputActionForTag(VestigeGameplayTags::Input_Move, true);
						ASSERT_THAT(IsNotNull(Move));
						const auto* Input = CastChecked<UEnhancedPlayerInput>(Controller->PlayerInput);

						// Check applied mappings rather than the asset: user profiles can apply one direction's modifiers to another key.
						struct FVestigeMovementKey
						{
							FKey Key;
							FVector2D Value;
						};
						const FVestigeMovementKey Directions[] = {{EKeys::W, {0, 1}}, {EKeys::Up, {0, 1}}, {EKeys::S, {0, -1}},
							{EKeys::Down, {0, -1}}, {EKeys::A, {-1, 0}}, {EKeys::Left, {-1, 0}}, {EKeys::D, {1, 0}},
							{EKeys::Right, {1, 0}}};
						for (const auto& Direction : Directions)
						{
							bool bMapped = false;
							for (const FEnhancedActionKeyMapping& Mapping : Input->GetEnhancedActionMappingsView())
							{
								if (Mapping.Key != Direction.Key || Mapping.Action != Move)
								{
									continue;
								}
								bMapped = true;
								FInputActionValue Press(FVector2D(1, 0));
								for (const UInputModifier* Modifier : Mapping.Modifiers)
								{
									Press = Modifier->ModifyRaw(Input, Press, 0.f);
								}
								ASSERT_THAT(IsTrue(Press.Get<FVector2D>().Equals(Direction.Value), *Direction.Key.ToString()));
							}
							ASSERT_THAT(IsTrue(bMapped, *Direction.Key.ToString()));
						}
					});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
