// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/VestigeVoiceComponent.h"
#include "Audio/VestigeVoiceLibrary.h"
#include "Characters/VestigeConversationComponent.h"
#include "Characters/VestigeDialogueSettings.h"
#include "Components/ActorTestSpawner.h"
#include "Components/AudioComponent.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeDialogueData.h"
#include "Content/VestigeVoiceData.h"
#include "CQTest.h"
#include "Engine/Engine.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/Actor.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Internationalization/Text.h"
#include "Player/VestigePlayerState.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
#include "Time/VestigeClockSaveData.h"
#include "Time/VestigeClockSubsystem.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

// Voice clips for string table texts (Systems/28-Voice.md): the library that finds a clip from a text, the voice component that plays
// the clip of the line the conversation component shows, and Hob's real voice set. The tests read what was asked of the audio component,
// never what was heard.

// A namespace keeps the fixtures' short names from hiding other declarations in unity builds.
namespace VestigeVoiceTests
{
	const FName TableId(TEXT("VestigeVoiceTests.Table"));
	const FName OtherTableId(TEXT("VestigeVoiceTests.OtherTable"));

	const TCHAR* const DialogueTablePath = TEXT("/Game/Vestige/Dialogue/ST_Dialogue.ST_Dialogue");
	const TCHAR* const HobVoiceId = TEXT("Base.Hob");
	const TCHAR* const VoiceClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_Voice.SCL_Voice");
	const TCHAR* const OverallClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_Overall.SCL_Overall");
	const TCHAR* const VoiceAttenuationPath = TEXT("/Game/Vestige/Audio/Mix/ATT_Voice.ATT_Voice");

	/** The six texts of Hob that are voiced. */
	const TCHAR* const HobVoicedKeys[] = {TEXT("Hob.Meet.010"), TEXT("Hob.Greet.Morning.1"), TEXT("Hob.Greet.Evening.2"),
		TEXT("Hob.Again.1"), TEXT("Hob.Passing.Harvest"), TEXT("Hob.Passing.Late")};

	constexpr float MaxVoiceSeconds = 8.f;
	constexpr int32 MonoChannels = 1;
	constexpr float MorningHour = 8.f;
	constexpr double MeetingPlace = 3000.0;

	/** Registers the tests' two string tables, each with the keys A, B and C. Once: registering a table twice asserts. */
	void RegisterTables()
	{
		if (FStringTableRegistry::Get().FindStringTable(TableId).IsValid())
		{
			return;
		}
		LOCTABLE_NEW("VestigeVoiceTests.Table", "VestigeVoiceTests");
		LOCTABLE_SETSTRING("VestigeVoiceTests.Table", "A", "Hello there.");
		LOCTABLE_SETSTRING("VestigeVoiceTests.Table", "B", "Good day.");
		LOCTABLE_SETSTRING("VestigeVoiceTests.Table", "C", "Mind the gate.");
		LOCTABLE_NEW("VestigeVoiceTests.OtherTable", "VestigeVoiceTests");
		LOCTABLE_SETSTRING("VestigeVoiceTests.OtherTable", "A", "Hello there.");
	}

	FText TextOf(const TCHAR* Key, FName Table = TableId)
	{
		return FText::FromStringTable(Table, Key);
	}

	FVestigeVoiceLine MakeVoice(const FText& Text, USoundWave* Wave, const FString& Recorded = FString())
	{
		FVestigeVoiceLine Voice;
		Voice.Text = Text;
		if (Wave)
		{
			Voice.Sound = TSoftObjectPtr<USoundBase>(Wave);
		}
		Voice.RecordedText = Recorded.IsEmpty() ? Text.ToString() : Recorded;
		return Voice;
	}

	FVestigeDialogueLine MakeLine(FName Id, const FText& Text, FName Next = NAME_None)
	{
		FVestigeDialogueLine Line;
		Line.LineId = Id;
		Line.Texts.Add(Text);
		Line.Next = Next;
		return Line;
	}

	/** The string table key of Text, or an empty string when it isn't from one. */
	FString GetKey(const FText& Text)
	{
		FName Table;
		FString Key;
		return FTextInspector::GetTableIdAndKey(Text, Table, Key) ? Key : FString();
	}

	/** Whether Library finds Wave as the clip of Text. */
	bool Voices(const FVestigeVoiceLibrary& Library, const FText& Text, const USoundWave* Wave)
	{
		const TSoftObjectPtr<USoundBase>* Clip = Library.Find(Text);
		return Clip && Clip->Get() == Wave;
	}

	// ------------------------------------------------------------------------------------------------------------------------------
	// The library: which clip voices a text.
	// ------------------------------------------------------------------------------------------------------------------------------

	TEST_CLASS(Library, "Vestige.Voice")
	{
		FActorTestSpawner Spawner;
		USoundWave* WaveOne = nullptr;
		USoundWave* WaveTwo = nullptr;
		USoundWave* WaveThree = nullptr;

		BEFORE_EACH()
		{
			RegisterTables();
			WaveOne = &Spawner.SpawnObject<USoundWave>();
			WaveTwo = &Spawner.SpawnObject<USoundWave>();
			WaveThree = &Spawner.SpawnObject<USoundWave>();
		}

		UVestigeVoiceData& MakeSet(const TCHAR* Id, int32 Priority, TArray<FVestigeVoiceLine> Voices)
		{
			UVestigeVoiceData& Set = Spawner.SpawnObject<UVestigeVoiceData>();
			Set.SetContentIdForTests(Id);
			Set.SetPriorityForTests(Priority);
			Set.SetVoicesForTests(Voices);
			return Set;
		}

		TEST_METHOD(AVoiceIsFoundByItsTablesKey)
		{
			UVestigeVoiceData& Set = MakeSet(TEXT("Test.Voices"), 0, {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			FVestigeVoiceLibrary Library;
			Library.Build({&Set});

			ASSERT_THAT(IsTrue(Voices(Library, TextOf(TEXT("A")), WaveOne)));
			// The same key in another table, a text that only reads the same and a culture-invariant text have no voice.
			ASSERT_THAT(IsNull(Library.Find(TextOf(TEXT("A"), OtherTableId))));
			ASSERT_THAT(IsNull(Library.Find(FText::AsCultureInvariant(TEXT("Hello there.")))));
			ASSERT_THAT(IsNull(Library.Find(FText::GetEmpty())));
		}

		TEST_METHOD(ATextWithoutAVoiceFindsNone)
		{
			FVestigeVoiceLibrary Empty;
			ASSERT_THAT(IsTrue(Empty.IsEmpty()));
			ASSERT_THAT(IsNull(Empty.Find(TextOf(TEXT("A")))));

			UVestigeVoiceData& Set = MakeSet(TEXT("Test.Voices"), 0, {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			FVestigeVoiceLibrary Library;
			Library.Build({&Set});

			ASSERT_THAT(IsFalse(Library.IsEmpty()));
			ASSERT_THAT(IsNull(Library.Find(TextOf(TEXT("B")))));
		}

		TEST_METHOD(ARowWithoutAClipOrATableTextIsLeftOut)
		{
			FVestigeVoiceLine NoClip = MakeVoice(TextOf(TEXT("A")), nullptr);
			FVestigeVoiceLine NoTable = MakeVoice(FText::AsCultureInvariant(TEXT("Plain")), WaveOne);
			UVestigeVoiceData& Set = MakeSet(TEXT("Test.Voices"), 0, {NoClip, NoTable, MakeVoice(TextOf(TEXT("B")), WaveTwo)});
			FVestigeVoiceLibrary Library;
			Library.Build({&Set, nullptr});

			ASSERT_THAT(IsNull(Library.Find(TextOf(TEXT("A")))));
			ASSERT_THAT(IsTrue(Voices(Library, TextOf(TEXT("B")), WaveTwo)));
			TArray<FSoftObjectPath> Paths;
			Library.GetSoundPaths(Paths);
			ASSERT_THAT(AreEqual(Paths.Num(), 1));
		}

		TEST_METHOD(AHigherPrioritySetReplacesAVoice)
		{
			UVestigeVoiceData& Base =
				MakeSet(TEXT("Test.Base"), 0, {MakeVoice(TextOf(TEXT("A")), WaveOne), MakeVoice(TextOf(TEXT("B")), WaveTwo)});
			UVestigeVoiceData& Mod = MakeSet(TEXT("Test.Mod"), 10, {MakeVoice(TextOf(TEXT("A")), WaveThree)});

			// Whatever order the sets come in.
			for (const bool bModFirst : {false, true})
			{
				FVestigeVoiceLibrary Library;
				if (bModFirst)
				{
					Library.Build({&Mod, &Base});
				}
				else
				{
					Library.Build({&Base, &Mod});
				}

				ASSERT_THAT(IsTrue(Voices(Library, TextOf(TEXT("A")), WaveThree)));
				ASSERT_THAT(IsTrue(Voices(Library, TextOf(TEXT("B")), WaveTwo)));
			}
		}

		TEST_METHOD(ATieAtOnePriorityPicksTheLowerIdAndWarns)
		{
			UVestigeVoiceData& SetB = MakeSet(TEXT("Test.SetB"), 5, {MakeVoice(TextOf(TEXT("A")), WaveTwo)});
			UVestigeVoiceData& SetA = MakeSet(TEXT("Test.SetA"), 5, {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			TestRunner->AddExpectedMessagePlain(TEXT("both voice"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);

			FVestigeVoiceLibrary First;
			First.Build({&SetB, &SetA});
			FVestigeVoiceLibrary Second;
			Second.Build({&SetA, &SetB});

			ASSERT_THAT(IsTrue(Voices(First, TextOf(TEXT("A")), WaveOne)));
			ASSERT_THAT(IsTrue(Voices(Second, TextOf(TEXT("A")), WaveOne)));
		}

		TEST_METHOD(OnlyTheWinningClipsAreLoaded)
		{
			UVestigeVoiceData& Base =
				MakeSet(TEXT("Test.Base"), 0, {MakeVoice(TextOf(TEXT("A")), WaveOne), MakeVoice(TextOf(TEXT("B")), WaveTwo)});
			UVestigeVoiceData& Mod = MakeSet(TEXT("Test.Mod"), 10, {MakeVoice(TextOf(TEXT("A")), WaveThree)});
			FVestigeVoiceLibrary Library;
			Library.Build({&Base, &Mod});

			TArray<FSoftObjectPath> Paths;
			Library.GetSoundPaths(Paths);

			ASSERT_THAT(AreEqual(Paths.Num(), 2));
			ASSERT_THAT(IsTrue(Paths.Contains(FSoftObjectPath(WaveTwo))));
			ASSERT_THAT(IsTrue(Paths.Contains(FSoftObjectPath(WaveThree))));
			ASSERT_THAT(IsFalse(Paths.Contains(FSoftObjectPath(WaveOne))));
		}

		TEST_METHOD(BuildingAgainReplacesTheClips)
		{
			UVestigeVoiceData& First = MakeSet(TEXT("Test.First"), 0, {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			UVestigeVoiceData& Second = MakeSet(TEXT("Test.Second"), 0, {MakeVoice(TextOf(TEXT("B")), WaveTwo)});
			FVestigeVoiceLibrary Library;
			Library.Build({&First});

			Library.Build({&Second});

			ASSERT_THAT(IsNull(Library.Find(TextOf(TEXT("A")))));
			ASSERT_THAT(IsTrue(Voices(Library, TextOf(TEXT("B")), WaveTwo)));
		}
	};

#if WITH_EDITOR
	// ------------------------------------------------------------------------------------------------------------------------------
	// Data validation.
	// ------------------------------------------------------------------------------------------------------------------------------

	TEST_CLASS(Validation, "Vestige.Voice")
	{
		FActorTestSpawner Spawner;
		USoundWave* Wave = nullptr;

		BEFORE_EACH()
		{
			RegisterTables();
			Wave = &Spawner.SpawnObject<USoundWave>();
		}

		/** Validates a set with the rows; returns its result and fills Context. */
		EDataValidationResult Validate(TArray<FVestigeVoiceLine> Voices, FDataValidationContext& Context)
		{
			UVestigeVoiceData& Set = Spawner.SpawnObject<UVestigeVoiceData>();
			Set.SetContentIdForTests(TEXT("Test.Validate"));
			Set.SetVoicesForTests(Voices);
			return Set.IsDataValid(Context);
		}

		TEST_METHOD(AWellFormedVoiceSetIsValid)
		{
			FDataValidationContext Context;
			const EDataValidationResult Result =
				Validate({MakeVoice(TextOf(TEXT("A")), Wave), MakeVoice(TextOf(TEXT("B")), Wave)}, Context);

			ASSERT_THAT(IsTrue(Result != EDataValidationResult::Invalid));
			ASSERT_THAT(AreEqual(Context.GetNumErrors(), 0));
			ASSERT_THAT(AreEqual(Context.GetNumWarnings(), 0));
		}

		TEST_METHOD(ATextTwiceInOneSetIsAnError)
		{
			FDataValidationContext Context;
			const EDataValidationResult Result =
				Validate({MakeVoice(TextOf(TEXT("A")), Wave), MakeVoice(TextOf(TEXT("A")), Wave)}, Context);

			ASSERT_THAT(IsTrue(Result == EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(Context.GetNumErrors() >= 1));
		}

		TEST_METHOD(ATextNotFromATableIsAnError)
		{
			FDataValidationContext Context;
			const EDataValidationResult Result = Validate({MakeVoice(FText::AsCultureInvariant(TEXT("Plain")), Wave)}, Context);

			ASSERT_THAT(IsTrue(Result == EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(Context.GetNumErrors() >= 1));
		}

		TEST_METHOD(AKeyTheTableLacksIsAnError)
		{
			FDataValidationContext Context;
			const EDataValidationResult Result = Validate({MakeVoice(TextOf(TEXT("Missing")), Wave, TEXT("Words."))}, Context);

			ASSERT_THAT(IsTrue(Result == EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(Context.GetNumErrors() >= 1));
		}

		TEST_METHOD(ARowWithNoSoundIsAnError)
		{
			FDataValidationContext Context;
			const EDataValidationResult Result = Validate({MakeVoice(TextOf(TEXT("A")), nullptr)}, Context);

			ASSERT_THAT(IsTrue(Result == EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(Context.GetNumErrors() >= 1));
		}

		TEST_METHOD(ARowWithNoRecordedTextIsAnError)
		{
			FVestigeVoiceLine Voice = MakeVoice(TextOf(TEXT("A")), Wave);
			Voice.RecordedText.Empty();
			FDataValidationContext Context;

			const EDataValidationResult Result = Validate({Voice}, Context);

			ASSERT_THAT(IsTrue(Result == EDataValidationResult::Invalid));
			ASSERT_THAT(IsTrue(Context.GetNumErrors() >= 1));
		}

		TEST_METHOD(AVoiceWhoseRecordedTextDiffersWarns)
		{
			FDataValidationContext Context;
			const EDataValidationResult Result = Validate({MakeVoice(TextOf(TEXT("A")), Wave, TEXT("Hullo there."))}, Context);

			ASSERT_THAT(IsTrue(Result != EDataValidationResult::Invalid));
			ASSERT_THAT(AreEqual(Context.GetNumErrors(), 0));
			ASSERT_THAT(IsTrue(Context.GetNumWarnings() >= 1));
		}
	};
#endif // WITH_EDITOR

	// ------------------------------------------------------------------------------------------------------------------------------
	// The component: playing the voice of the line the conversation component shows.
	// ------------------------------------------------------------------------------------------------------------------------------

	TEST_CLASS(Playback, "Vestige.Voice")
	{
		FActorTestSpawner Spawner;
		UVestigeContentCatalog* Catalog = nullptr;
		UVestigeClockSubsystem* Clock = nullptr;
		AVestigePlayerState* PlayerState = nullptr;
		UVestigeConversationComponent* Talk = nullptr;
		UVestigeCharacterData* Speaker = nullptr;
		AActor* SpeakerActor = nullptr;
		AActor* VoiceActor = nullptr;
		UVestigeVoiceComponent* Voice = nullptr;
		USoundWave* WaveOne = nullptr;
		USoundWave* WaveTwo = nullptr;
		int32 Ended = 0;

		BEFORE_EACH()
		{
			RegisterTables();
			Spawner.InitializeGameSubsystems();
			Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			ASSERT_THAT(IsNotNull(Clock));

			PlayerState = &Spawner.SpawnActor<AVestigePlayerState>();
			PlayerState->DispatchBeginPlay();
			Talk = PlayerState->FindComponentByClass<UVestigeConversationComponent>();
			ASSERT_THAT(IsNotNull(Talk));
			Talk->OnPassingLineEnded.AddLambda(
				[this]()
				{
					++Ended;
				});

			Speaker = &Spawner.SpawnObject<UVestigeCharacterData>();
			Speaker->SetContentIdForTests(TEXT("Test.Speaker"));
			Speaker->SetDisplayNameForTests(FText::AsCultureInvariant(TEXT("Tester")));
			ASSERT_THAT(IsTrue(Catalog->AddForTests(*Speaker)));
			SpeakerActor = &Spawner.SpawnActor<AActor>();
			USceneComponent* SpeakerRoot = NewObject<USceneComponent>(SpeakerActor);
			SpeakerActor->SetRootComponent(SpeakerRoot);
			SpeakerRoot->RegisterComponent();
			SpeakerActor->SetActorLocation(FVector(MeetingPlace, 500.0, 0.0));

			// The catalogue holds Hob's real voice set; an empty set of the same ID replaces it, so these tests hear only their own sets.
			AddVoiceSet(HobVoiceId, {});

			FVestigeClockSaveData Data;
			Data.Day = 1;
			Data.TimeOfDay = MorningHour;
			Clock->RestoreFromSaveData(Data);

			VoiceActor = &Spawner.SpawnActor<AActor>();
			Voice = NewObject<UVestigeVoiceComponent>(VoiceActor);
			Voice->RegisterComponent();
			VoiceActor->DispatchBeginPlay();

			WaveOne = &Spawner.SpawnObject<USoundWave>();
			WaveTwo = &Spawner.SpawnObject<USoundWave>();
		}

		// ---- Helpers ----

		void AddVoiceSet(const TCHAR* Id, TArray<FVestigeVoiceLine> Voices)
		{
			UVestigeVoiceData& Set = Spawner.SpawnObject<UVestigeVoiceData>();
			Set.SetContentIdForTests(Id);
			Set.SetVoicesForTests(Voices);
			Catalog->AddForTests(Set);
		}

		void AddDialogue(const TCHAR* Id, EVestigeDialogueDelivery Delivery, TArray<FVestigeDialogueLine> Lines)
		{
			UVestigeDialogueData& Dialogue = Spawner.SpawnObject<UVestigeDialogueData>();
			Dialogue.SetContentIdForTests(Id);
			Dialogue.SetSpeakerForTests(Speaker->GetPrimaryAssetId());
			Dialogue.SetPriorityForTests(10);
			Dialogue.SetDeliveryForTests(Delivery);
			Dialogue.SetLinesForTests(MoveTemp(Lines));
			Catalog->AddForTests(Dialogue);
		}

		/** A talk of the lines, the second one after the first. */
		void AddTalk(const TCHAR* FirstKey, const TCHAR* SecondKey = nullptr)
		{
			TArray<FVestigeDialogueLine> Lines = {MakeLine(TEXT("First"), TextOf(FirstKey))};
			if (SecondKey)
			{
				Lines.Add(MakeLine(TEXT("Second"), TextOf(SecondKey)));
			}
			AddDialogue(TEXT("Test.Talk"), EVestigeDialogueDelivery::Talk, MoveTemp(Lines));
		}

		void AddPassing(const TCHAR* Key)
		{
			AddDialogue(TEXT("Test.Passing"), EVestigeDialogueDelivery::Passing, {MakeLine(TEXT("Passing"), TextOf(Key))});
		}

		bool StartTalk() { return Talk->StartConversation(*SpeakerActor, *Speaker); }

		bool Say() { return Talk->SayPassingLine(*SpeakerActor, *Speaker); }

		const USoundBase* Playing() const { return Voice->GetPlayingSound(); }

		/** The sound the voice's audio component was last given, or nullptr before it has one. */
		const USoundBase* AudioSound() const
		{
			const UAudioComponent* Audio = Voice->GetAudioComponentForTests();
			return Audio ? Audio->Sound.Get() : nullptr;
		}

		void TickTimers(double Seconds)
		{
			FTimerManager& Timers = Spawner.GetWorld().GetTimerManager();
			++GFrameCounter;
			Timers.Tick(0.f);
			++GFrameCounter;
			Timers.Tick(static_cast<float>(Seconds));
		}

		void EndPlay() { VoiceActor->RouteEndPlay(EEndPlayReason::Destroyed); }

		// ---- Talks ----

		TEST_METHOD(ATalksLinePlaysItsVoiceFlat)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			AddTalk(TEXT("A"));
			Voice->Follow(*Talk);

			ASSERT_THAT(IsTrue(StartTalk()));

			ASSERT_THAT(IsTrue(Playing() == WaveOne));
			ASSERT_THAT(IsTrue(AudioSound() == WaveOne));
			ASSERT_THAT(IsFalse(Voice->GetAudioComponentForTests()->bAllowSpatialization));
			ASSERT_THAT(IsFalse(Voice->GetAudioComponentForTests()->bIsUISound));
			ASSERT_THAT(IsTrue(Talk->GetLineText().ToString() == TEXT("Hello there.")));
		}

		TEST_METHOD(AdvancingPlaysTheNextLinesVoice)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne), MakeVoice(TextOf(TEXT("B")), WaveTwo)});
			AddTalk(TEXT("A"), TEXT("B"));
			Voice->Follow(*Talk);
			ASSERT_THAT(IsTrue(StartTalk()));
			ASSERT_THAT(IsTrue(Playing() == WaveOne));

			Talk->Advance();

			ASSERT_THAT(IsTrue(Playing() == WaveTwo));
			ASSERT_THAT(IsTrue(AudioSound() == WaveTwo));
		}

		TEST_METHOD(ALineWithoutAVoiceStopsThePreviousOne)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			AddTalk(TEXT("A"), TEXT("B"));
			Voice->Follow(*Talk);
			ASSERT_THAT(IsTrue(StartTalk()));
			ASSERT_THAT(IsTrue(Playing() == WaveOne));

			Talk->Advance();

			ASSERT_THAT(IsNull(Playing()));
			ASSERT_THAT(IsTrue(Talk->GetLineText().ToString() == TEXT("Good day.")));
		}

		TEST_METHOD(EndingATalkByItsLastLineStopsTheVoice)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			AddTalk(TEXT("A"));
			Voice->Follow(*Talk);
			ASSERT_THAT(IsTrue(StartTalk()));
			ASSERT_THAT(IsTrue(Playing() == WaveOne));

			Talk->Advance();

			ASSERT_THAT(IsFalse(Talk->IsInConversation()));
			ASSERT_THAT(IsNull(Playing()));
		}

		TEST_METHOD(EndingATalkEarlyStopsTheVoice)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			AddTalk(TEXT("A"), TEXT("B"));
			Voice->Follow(*Talk);
			ASSERT_THAT(IsTrue(StartTalk()));
			ASSERT_THAT(IsTrue(Playing() == WaveOne));

			Talk->EndConversation();

			ASSERT_THAT(IsNull(Playing()));
		}

		TEST_METHOD(AClipNotYetLoadedIsSilentAndTheLineStillShows)
		{
			// A path nothing has loaded: the voice is a soft reference that doesn't resolve.
			FVestigeVoiceLine Unloaded = MakeVoice(TextOf(TEXT("A")), nullptr);
			Unloaded.Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Engine/Transient.VestigeVoiceTestsNotLoaded")));
			AddVoiceSet(TEXT("Test.Voices"), {Unloaded});
			AddTalk(TEXT("A"));
			Voice->Follow(*Talk);

			ASSERT_THAT(IsTrue(StartTalk()));

			ASSERT_THAT(IsTrue(Talk->GetLineText().ToString() == TEXT("Hello there.")));
			ASSERT_THAT(IsNull(Playing()));
			ASSERT_THAT(IsNull(AudioSound()));
		}

		// ---- Passing lines ----

		TEST_METHOD(APassingLinePlaysItsVoiceAtTheSpeaker)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			AddPassing(TEXT("A"));
			Voice->Follow(*Talk);

			ASSERT_THAT(IsTrue(Say()));

			ASSERT_THAT(IsTrue(Playing() == WaveOne));
			const UAudioComponent* Audio = Voice->GetAudioComponentForTests();
			ASSERT_THAT(IsNotNull(Audio));
			ASSERT_THAT(IsTrue(Audio->bAllowSpatialization));
			ASSERT_THAT(IsTrue(Audio->GetComponentLocation().Equals(SpeakerActor->GetActorLocation(), 1.0)));
		}

		TEST_METHOD(ThePassingVoiceStopsWithItsCaption)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			AddPassing(TEXT("A"));
			Voice->Follow(*Talk);
			ASSERT_THAT(IsTrue(Say()));
			ASSERT_THAT(IsTrue(Playing() == WaveOne));

			TickTimers(Talk->GetPassingLineDuration() + 0.1);

			ASSERT_THAT(IsTrue(Ended == 1));
			ASSERT_THAT(IsNull(Playing()));
		}

		TEST_METHOD(StartingATalkStopsThePassingVoice)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			AddPassing(TEXT("A"));
			AddTalk(TEXT("C"));
			Voice->Follow(*Talk);
			ASSERT_THAT(IsTrue(Say()));
			ASSERT_THAT(IsTrue(Playing() == WaveOne));

			ASSERT_THAT(IsTrue(StartTalk()));

			// The talk's first line has no voice, so nothing plays: the passing voice ended with its caption.
			ASSERT_THAT(IsTrue(Ended == 1));
			ASSERT_THAT(IsNull(Playing()));
		}

		TEST_METHOD(ATalkStartedOverAPassingLinePlaysItsOwnVoice)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne), MakeVoice(TextOf(TEXT("C")), WaveTwo)});
			AddPassing(TEXT("A"));
			AddTalk(TEXT("C"));
			Voice->Follow(*Talk);
			ASSERT_THAT(IsTrue(Say()));

			ASSERT_THAT(IsTrue(StartTalk()));

			// The passing line ends first, so it doesn't stop the talk's first line.
			ASSERT_THAT(IsTrue(Playing() == WaveTwo));
			ASSERT_THAT(IsFalse(Voice->GetAudioComponentForTests()->bAllowSpatialization));
		}

		// ---- Following ----

		TEST_METHOD(WithoutAConversationNothingPlays)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			AddTalk(TEXT("A"));

			ASSERT_THAT(IsTrue(StartTalk()));

			ASSERT_THAT(IsNull(Playing()));
			ASSERT_THAT(IsNull(Voice->GetAudioComponentForTests()));
			ASSERT_THAT(IsFalse(Voice->GetLoadHandleForTests().IsValid()));
		}

		TEST_METHOD(NoVoiceSetsAsksForNothing)
		{
			// Hob's real set is replaced by an empty one, so no set has a clip: nothing is asked for and no handle is kept.
			Voice->Follow(*Talk);

			ASSERT_THAT(IsFalse(Voice->GetLoadHandleForTests().IsValid()));
		}

		TEST_METHOD(TheClipsAreLoadedWhenTheComponentStartsToFollow)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});

			Voice->Follow(*Talk);

			ASSERT_THAT(IsTrue(Voice->GetLoadHandleForTests().IsValid()));
		}

		TEST_METHOD(FollowingAgainListensOnce)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			Voice->Follow(*Talk);
			Voice->Follow(*Talk);

			// RemoveAll says how many bindings it removed.
			ASSERT_THAT(AreEqual(Talk->OnLineChanged.RemoveAll(Voice), 1));
			ASSERT_THAT(AreEqual(Talk->OnConversationEnded.RemoveAll(Voice), 1));
			ASSERT_THAT(AreEqual(Talk->OnPassingLineStarted.RemoveAll(Voice), 1));
			ASSERT_THAT(AreEqual(Talk->OnPassingLineEnded.RemoveAll(Voice), 1));
		}

		TEST_METHOD(EndPlayStopsTheVoiceAndUnbinds)
		{
			AddVoiceSet(TEXT("Test.Voices"), {MakeVoice(TextOf(TEXT("A")), WaveOne)});
			AddTalk(TEXT("A"), TEXT("A"));
			Voice->Follow(*Talk);
			ASSERT_THAT(IsTrue(StartTalk()));
			ASSERT_THAT(IsTrue(Playing() == WaveOne));

			EndPlay();

			ASSERT_THAT(IsNull(Playing()));
			ASSERT_THAT(IsFalse(Talk->OnLineChanged.IsBoundToObject(Voice)));
			ASSERT_THAT(IsFalse(Talk->OnConversationEnded.IsBoundToObject(Voice)));
			ASSERT_THAT(IsFalse(Talk->OnPassingLineStarted.IsBoundToObject(Voice)));
			ASSERT_THAT(IsFalse(Talk->OnPassingLineEnded.IsBoundToObject(Voice)));

			// The line that follows is not voiced by a component that has ended.
			Talk->Advance();
			ASSERT_THAT(IsNull(Playing()));
		}

		TEST_METHOD(EndPlayBeforeTheLoadEndsRunsNoCompletion)
		{
			// A clip nothing has loaded, so its load is still pending when the play ends.
			FVestigeVoiceLine Pending = MakeVoice(TextOf(TEXT("A")), nullptr);
			Pending.Sound = TSoftObjectPtr<USoundBase>(
				FSoftObjectPath(TEXT("/Game/Vestige/Audio/Voices/Hob/S_VestigeVoiceTestsNotThere.S_VestigeVoiceTestsNotThere")));
			AddVoiceSet(TEXT("Test.Voices"), {Pending});
			Voice->Follow(*Talk);
			const TSharedPtr<FStreamableHandle> Handle = Voice->GetLoadHandleForTests();
			ASSERT_THAT(IsTrue(Handle.IsValid()));
			ASSERT_THAT(IsTrue(Handle->IsLoadingInProgress()));

			EndPlay();

			// Cancelled, not released: a released handle would still call back about the missing clip, a warning that fails this test.
			ASSERT_THAT(IsTrue(Handle->WasCanceled()));
			ASSERT_THAT(IsFalse(Voice->GetLoadHandleForTests().IsValid()));
		}
	};

	// ------------------------------------------------------------------------------------------------------------------------------
	// Hob's real voice set.
	// ------------------------------------------------------------------------------------------------------------------------------

	TEST_CLASS(Hob, "Vestige.Voice")
	{
		FActorTestSpawner Spawner;
		UVestigeContentCatalog* Catalog = nullptr;
		const UVestigeVoiceData* HobSet = nullptr;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			HobSet = Catalog->Find<UVestigeVoiceData>(FPrimaryAssetId(UVestigeVoiceData::AssetType, HobVoiceId));
			ASSERT_THAT(IsNotNull(HobSet));
			// The dialogue table is an asset: load it so its entries are registered.
			ASSERT_THAT(IsNotNull(LoadObject<UStringTable>(nullptr, DialogueTablePath)));
		}

		/** The clip of every voiced text of Hob, loaded for the check. */
		USoundWave* LoadWave(const FVestigeVoiceLine& Line)
		{
			return Cast<USoundWave>(Line.Sound.LoadSynchronous());
		}

		TEST_METHOD(HobsSixTextsAreVoiced)
		{
			TSet<FString> Keys;
			for (const FVestigeVoiceLine& Line : HobSet->GetVoices())
			{
				Keys.Add(GetKey(Line.Text));
			}

			ASSERT_THAT(AreEqual(HobSet->GetVoices().Num(), UE_ARRAY_COUNT(HobVoicedKeys)));
			for (const TCHAR* Key : HobVoicedKeys)
			{
				ASSERT_THAT(IsTrue(Keys.Contains(Key), Key));
			}
			ASSERT_THAT(AreEqual(HobSet->GetPriority(), 0));
		}

		TEST_METHOD(EveryVoicedTextIsInADialogue)
		{
			TArray<const UVestigeContentData*> Dialogues;
			Catalog->FindAll(UVestigeDialogueData::AssetType, Dialogues);
			TSet<FString> Said;
			for (const UVestigeContentData* Content : Dialogues)
			{
				for (const FVestigeDialogueLine& Line : Cast<UVestigeDialogueData>(Content)->GetLines())
				{
					for (const FText& Text : Line.Texts)
					{
						Said.Add(GetKey(Text));
					}
				}
			}

			for (const FVestigeVoiceLine& Line : HobSet->GetVoices())
			{
				ASSERT_THAT(IsTrue(Said.Contains(GetKey(Line.Text)), GetKey(Line.Text)));
			}
		}

		TEST_METHOD(EveryVoiceMatchesItsCurrentText)
		{
			const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(FName(DialogueTablePath));
			ASSERT_THAT(IsTrue(Table.IsValid()));
			for (const FVestigeVoiceLine& Line : HobSet->GetVoices())
			{
				FName TextTable;
				FString Key;
				ASSERT_THAT(IsTrue(FTextInspector::GetTableIdAndKey(Line.Text, TextTable, Key)));
				ASSERT_THAT(IsTrue(TextTable == FName(DialogueTablePath), Key));
				FString Source;
				ASSERT_THAT(IsTrue(Table->GetSourceString(FTextKey(Key), Source), Key));

				// A reworded text needs a new clip: don't copy the new text here without listening to the clip.
				ASSERT_THAT(IsTrue(Line.RecordedText == Source, Key));
			}
		}

		TEST_METHOD(EveryVoiceIsAMonoRetainedOneShotInTheVoiceCategory)
		{
			const USoundClass* VoiceClass = LoadObject<USoundClass>(nullptr, VoiceClassPath);
			const USoundClass* OverallClass = LoadObject<USoundClass>(nullptr, OverallClassPath);
			const USoundAttenuation* Attenuation = LoadObject<USoundAttenuation>(nullptr, VoiceAttenuationPath);
			ASSERT_THAT(IsNotNull(VoiceClass));
			ASSERT_THAT(IsNotNull(OverallClass));
			ASSERT_THAT(IsNotNull(Attenuation));
			ASSERT_THAT(IsTrue(VoiceClass->ParentClass == OverallClass));

			for (const FVestigeVoiceLine& Line : HobSet->GetVoices())
			{
				const FString Key = GetKey(Line.Text);
				const USoundWave* Wave = LoadWave(Line);
				ASSERT_THAT(IsNotNull(Wave, Key));
				ASSERT_THAT(AreEqual(Wave->NumChannels, MonoChannels, Key));
				ASSERT_THAT(IsFalse(Wave->bLooping, Key));
				ASSERT_THAT(IsTrue(Wave->SoundClassObject == VoiceClass, Key));
				ASSERT_THAT(IsTrue(Wave->AttenuationSettings == Attenuation, Key));
				// The property itself, not GetLoadingBehavior(true), which asserts unless the inherited behavior was cached first.
				ASSERT_THAT(IsTrue(Wave->LoadingBehavior == ESoundWaveLoadingBehavior::RetainOnLoad, Key));
				// The engine's own subtitles would draw over the dialogue box and the caption.
				ASSERT_THAT(IsTrue(Wave->Subtitles.IsEmpty(), Key));
				ASSERT_THAT(IsTrue(Wave->Duration > 0.f && Wave->Duration <= MaxVoiceSeconds, Key));
			}
		}

		TEST_METHOD(EveryPassingVoiceFitsItsCaption)
		{
			FVestigeVoiceLibrary Library;
			Library.Build({HobSet});
			TArray<const UVestigeContentData*> Dialogues;
			Catalog->FindAll(UVestigeDialogueData::AssetType, Dialogues);

			int32 Checked = 0;
			for (const UVestigeContentData* Content : Dialogues)
			{
				const UVestigeDialogueData* Dialogue = Cast<UVestigeDialogueData>(Content);
				if (Dialogue->GetDelivery() != EVestigeDialogueDelivery::Passing)
				{
					continue;
				}
				for (const FVestigeDialogueLine& Line : Dialogue->GetLines())
				{
					for (const FText& Text : Line.Texts)
					{
						const TSoftObjectPtr<USoundBase>* Clip = Library.Find(Text);
						if (!Clip)
						{
							continue;
						}
						const USoundWave* Wave = Cast<USoundWave>(Clip->LoadSynchronous());
						ASSERT_THAT(IsNotNull(Wave, GetKey(Text)));
						const float CaptionSeconds =
							UVestigeConversationComponent::GetPassingLineSeconds(Text, UVestigeDialogueSettings::Get());
						const FString Message = FString::Printf(
							TEXT("%s: the clip lasts %.2f s, its caption %.2f s"), *GetKey(Text), Wave->Duration, CaptionSeconds);
						ASSERT_THAT(IsTrue(Wave->Duration <= CaptionSeconds, Message));
						++Checked;
					}
				}
			}

			// Hob's two voiced passing lines.
			ASSERT_THAT(AreEqual(Checked, 2));
		}

		TEST_METHOD(TheCatalogueLoadsNoVoice)
		{
			const TSharedPtr<FStreamableHandle> Handle = Catalog->GetLoadHandleForTests();
			ASSERT_THAT(IsTrue(Handle.IsValid()));
			TArray<FSoftObjectPath> Requested;
			Handle->GetRequestedAssets(Requested);

			for (const FVestigeVoiceLine& Line : HobSet->GetVoices())
			{
				ASSERT_THAT(IsFalse(Requested.Contains(Line.Sound.ToSoftObjectPath()), GetKey(Line.Text)));
			}
		}
	};

	// ------------------------------------------------------------------------------------------------------------------------------
	// The HUD's wiring, in the running game (the one place that turns voices on).
	// ------------------------------------------------------------------------------------------------------------------------------

	/** How long the game gets to make the HUD. A broken wiring shows as this running out. */
	const FTimespan HudTimeout = FTimespan::FromSeconds(15.0);

	/** The local player's controller in the running game, or nullptr. */
	APlayerController* FindGameController()
	{
		if (!GEngine)
		{
			return nullptr;
		}
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game && Context.World())
			{
				return Context.World()->GetFirstPlayerController();
			}
		}
		return nullptr;
	}

	/** The voice component of the local player's HUD, or nullptr. */
	UVestigeVoiceComponent* FindHudVoice()
	{
		const APlayerController* Controller = FindGameController();
		const AHUD* Hud = Controller ? Controller->GetHUD() : nullptr;
		return Hud ? Hud->FindComponentByClass<UVestigeVoiceComponent>() : nullptr;
	}

	/** The player's own conversation component, or nullptr. */
	UVestigeConversationComponent* FindPlayerConversation()
	{
		const APlayerController* Controller = FindGameController();
		const APlayerState* PlayerState = Controller ? Controller->PlayerState.Get() : nullptr;
		return PlayerState ? PlayerState->FindComponentByClass<UVestigeConversationComponent>() : nullptr;
	}

	/** Runs only in an off-screen game (Tools/Verify-Vestige.ps1 -Game -Filter Vestige.Voice.Wiring): the HUD needs a local player. */
	TEST_CLASS_WITH_FLAGS(Wiring, "Vestige.Voice", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		TEST_METHOD(TheHudVoiceFollowsThePlayersConversation)
		{
			TestCommandBuilder.Until(TEXT("the HUD follows the player's conversation"),
				[]()
				{
					const UVestigeVoiceComponent* HudVoice = FindHudVoice();
					const UVestigeConversationComponent* Conversation = FindPlayerConversation();
					return HudVoice && Conversation && HudVoice->IsFollowingForTests(*Conversation);
				},
				HudTimeout);
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
