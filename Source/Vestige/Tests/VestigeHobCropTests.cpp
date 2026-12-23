// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Characters/VestigeConversationComponent.h"
#include "Characters/VestigeRelationshipComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Content/FarmCropData.h"
#include "Content/VestigeCalendar.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeDialogueData.h"
#include "Core/VestigeMilestoneSubsystem.h"
#include "CQTest.h"
#include "Farming/FarmField.h"
#include "Farming/FarmFieldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Internationalization/Text.h"
#include "Player/VestigePlayerState.h"
#include "Time/VestigeClockSaveData.h"
#include "Time/VestigeClockSubsystem.h"

// Hob's reminder of crops at risk, on the real data: the captions and talks, the days they are due and how often, with real crops
// planted on a real field (Systems/11-Dialogue.md, "Crops at risk").

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeHobCropTests
{
	// A function, not a static: UVestigeCharacterData::AssetType is another file's static, which a unity build may initialize after this one.
	FPrimaryAssetId HobId()
	{
		return FPrimaryAssetId(UVestigeCharacterData::AssetType, TEXT("Base.Hob"));
	}

	/** The string table key of Text, or an empty name when it isn't from one. */
	FName GetTableKey(const FText& Text)
	{
		FName TableId;
		FString Key;
		return FTextInspector::GetTableIdAndKey(Text, TableId, Key) ? FName(*Key) : NAME_None;
	}

	const FName AtRiskCaption(TEXT("Hob.Passing.CropsAtRisk"));
	const FName LastNightsCaption(TEXT("Hob.Passing.CropsLastNights"));
	const FName LostCaption(TEXT("Hob.Passing.CropsLost"));
	const FName AtRiskTalk1(TEXT("Hob.Crops.AtRisk.1"));
	const FName AtRiskTalk2(TEXT("Hob.Crops.AtRisk.2"));
	const FName LostTalk(TEXT("Hob.Crops.Lost.1"));

	TEST_CLASS(HobCrops, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeContentCatalog* Catalog = nullptr;
		UVestigeClockSubsystem* Clock = nullptr;
		UVestigeMilestoneSubsystem* Milestones = nullptr;
		UFarmFieldSubsystem* Fields = nullptr;
		AVestigePlayerState* PlayerState = nullptr;
		UVestigeConversationComponent* Talk = nullptr;
		UVestigeRelationshipComponent* Relationships = nullptr;
		const UVestigeCharacterData* Hob = nullptr;
		AActor* HobActor = nullptr;
		/** The next free row of the field's first column. */
		int32 NextRow = 0;

		/** Hob is met and every farm topic answered on day 1, so only the crop talks outrank a greeting. */
		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			Milestones = UVestigeMilestoneSubsystem::Get(&Spawner.GetWorld());
			Fields = UFarmFieldSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			ASSERT_THAT(IsNotNull(Clock));
			ASSERT_THAT(IsNotNull(Milestones));
			ASSERT_THAT(IsNotNull(Fields));

			PlayerState = &Spawner.SpawnActor<AVestigePlayerState>();
			PlayerState->DispatchBeginPlay();
			Talk = PlayerState->FindComponentByClass<UVestigeConversationComponent>();
			Relationships = PlayerState->FindComponentByClass<UVestigeRelationshipComponent>();
			ASSERT_THAT(IsNotNull(Talk));
			ASSERT_THAT(IsNotNull(Relationships));

			Hob = Catalog->Find<UVestigeCharacterData>(HobId());
			ASSERT_THAT(IsNotNull(Hob));
			HobActor = &Spawner.SpawnActor<AActor>();
			StartOver();
		}

		// ---- Helpers ----

		/** A player who has met Hob, with an empty farm and no milestone: no topic answered, so the event lines are still due. */
		void StartOverWithTopicsOpen()
		{
			Relationships->StartNewGame();
			Milestones->StartNewGame();
			ClearFarm();
			Relationships->RecordTalk(HobId(), 1);
		}

		/** The same, with every farm topic answered. */
		void StartOver()
		{
			StartOverWithTopicsOpen();
			for (const TCHAR* Topic : {TEXT("SeasonEnd"), TEXT("Harvest"), TEXT("Bin"), TEXT("Bloom"), TEXT("Sinkwort"), TEXT("Planting"),
					 TEXT("Dispensers"), TEXT("FarRows"), TEXT("Well")})
			{
				SetFlag(*(FString(TEXT("Topic.")) + Topic), 1);
			}
		}

		void ClearFarm()
		{
			Fields->StartNewGame();
			NextRow = 0;
		}

		/** Ends a line showing, as the day's end does, and moves the clock to Day at Hour. */
		void MoveTo(int32 Day, float Hour = 9.f)
		{
			Clock->EndDay();
			FVestigeClockSaveData Data;
			Data.Day = Day;
			Data.TimeOfDay = Hour;
			Clock->RestoreFromSaveData(Data);
		}

		/** Lets the quiet after a talk pass: world time doesn't move by itself in a test world. */
		void WaitOutTheQuiet() { Spawner.GetWorld().TimeSeconds += 60.0; }

		FGameplayTag Flag(const TCHAR* Name) const
		{
			return FGameplayTag::RequestGameplayTag(FName(*(FString(TEXT("Vestige.Relationship.")) + Name)));
		}

		void SetFlag(const TCHAR* Name, int32 Day) { Relationships->SetFlag(*Hob, Flag(Name), Day); }

		/** Plants the base crop CropId and grows it GrowthDays growth days, then leaves it dry. */
		void PlantCrop(const TCHAR* CropId, int32 GrowthDays = 0)
		{
			const UFarmCropData* Crop = Catalog->Find<UFarmCropData>(FPrimaryAssetId(UFarmCropData::AssetType, CropId));
			ASSERT_THAT(IsNotNull(Crop, CropId));
			UFarmField& Field = Fields->FindOrAddField(TEXT("Base.Farm"), FIntPoint(8, 8));
			// A row each, so a crop's growing nights don't touch the ones planted before.
			const FIntPoint Tile(0, NextRow++);
			Field.Till(Tile);
			ASSERT_THAT(IsTrue(Field.Plant(Tile, Crop)));
			for (int32 Night = 0; Night < GrowthDays; ++Night)
			{
				Field.Water(Tile);
				Field.AdvanceDay(1, 0);
			}
		}

		/** The farm holds one potato at risk on spring day Day (22 to 27): as many days short of ripe as nights are left. */
		void PlantAtRisk(int32 Day)
		{
			const int32 NightsLeft = Clock->GetCalendar().GetDaysPerSeason() - Day;
			PlantCrop(TEXT("Base.Potato"), 6 - NightsLeft);
		}

		/** A cabbage planted today can't ripen with six nights or fewer left. */
		void PlantLost() { PlantCrop(TEXT("Base.Cabbage")); }

		int32 YearDays() const { return Clock->GetCalendar().GetSeasons().Num() * Clock->GetCalendar().GetDaysPerSeason(); }

		void ExpectRisks(int32 AtRisk, int32 Lost)
		{
			const FFarmCropRiskCounts Counts = Fields->CountCropRisks();
			ASSERT_THAT(IsTrue(Counts.AtRisk == AtRisk && Counts.Lost == Lost,
				*FString::Printf(TEXT("day %d: %d at risk, %d lost"), Clock->GetCurrentDay(), Counts.AtRisk, Counts.Lost)));
		}

		/** Asks Hob for a line in passing now. Returns the key of the line said, or none. */
		FName Say() { return Talk->SayPassingLine(*HobActor, *Hob) ? GetTableKey(Talk->GetPassingLineText()) : NAME_None; }

		/** The key of the first line of the talk Hob gives now, which is then ended (an Escape). None when no talk starts. */
		FName TalkKey()
		{
			if (!Talk->StartConversation(*HobActor, *Hob))
			{
				return NAME_None;
			}
			const FName Key = GetTableKey(Talk->GetLineText());
			Talk->EndConversation();
			WaitOutTheQuiet();
			return Key;
		}

		bool IsCropLine(FName Key) const
		{
			return Key.ToString().StartsWith(TEXT("Hob.Crops.")) || Key.ToString().StartsWith(TEXT("Hob.Passing.Crops"));
		}

		/** Every Hob conversation of Delivery that applies to Context, highest priority first. */
		TArray<const UVestigeDialogueData*> FindMatching(const FVestigeDialogueContext& Context, EVestigeDialogueDelivery Delivery) const
		{
			TArray<const UVestigeContentData*> All;
			Catalog->FindAll(UVestigeDialogueData::AssetType, All);
			TArray<const UVestigeDialogueData*> Matching;
			for (const UVestigeContentData* Content : All)
			{
				const UVestigeDialogueData* Dialogue = Cast<UVestigeDialogueData>(Content);
				if (Dialogue && Dialogue->GetSpeaker() == HobId() && Dialogue->GetDelivery() == Delivery
					&& Dialogue->AreConditionsMet(Context))
				{
					Matching.Add(Dialogue);
				}
			}
			Matching.Sort(
				[](const UVestigeDialogueData& A, const UVestigeDialogueData& B)
				{
					return A.GetPriority() > B.GetPriority();
				});
			return Matching;
		}

		// ---- The captions ----

		TEST_METHOD(TheAtRiskCaptionComesOnDays22To25AndTheLastNightsOneOn26And27)
		{
			for (int32 Day = 22; Day <= 27; ++Day)
			{
				StartOver();
				MoveTo(Day);
				PlantAtRisk(Day);
				ExpectRisks(1, 0);

				const FName Expected = Day <= 25 ? AtRiskCaption : LastNightsCaption;
				ASSERT_THAT(IsTrue(Say() == Expected, *FString::Printf(TEXT("day %d"), Day)));
			}
		}

		TEST_METHOD(NothingIsSaidOnDay21OrDay28)
		{
			// Day 21 has seven nights left: a cabbage three days grown is at risk and a new one lost, a day too early to say.
			MoveTo(21);
			PlantCrop(TEXT("Base.Cabbage"), 3);
			PlantCrop(TEXT("Base.Cabbage"));
			ExpectRisks(1, 1);
			ASSERT_THAT(IsTrue(Say() == NAME_None));
			ASSERT_THAT(IsFalse(IsCropLine(TalkKey())));

			// Day 28 grows nothing more: the crop is lost, and it is too late to say.
			ClearFarm();
			MoveTo(28);
			PlantLost();
			ExpectRisks(0, 1);
			ASSERT_THAT(IsTrue(Say() == NAME_None));
			ASSERT_THAT(IsFalse(IsCropLine(TalkKey())));
		}

		TEST_METHOD(EachCropCaptionIsSaidOnceASeasonAndAgainTheNext)
		{
			// The base crops grow in spring only, so the next window is next spring's.
			for (const int32 YearStart : {0, YearDays()})
			{
				const FString Where = FString::Printf(TEXT("from day %d"), YearStart);
				ClearFarm();
				MoveTo(YearStart + 22);
				PlantAtRisk(22);
				PlantLost();
				ExpectRisks(1, 1);
				ASSERT_THAT(IsTrue(Say() == AtRiskCaption, *Where));

				ClearFarm();
				MoveTo(YearStart + 23);
				PlantAtRisk(23);
				PlantLost();
				ASSERT_THAT(IsTrue(Say() == LostCaption, *Where));

				ClearFarm();
				MoveTo(YearStart + 25);
				PlantAtRisk(25);
				PlantLost();
				ASSERT_THAT(IsTrue(Say() == NAME_None, *Where));

				ClearFarm();
				MoveTo(YearStart + 26);
				PlantAtRisk(26);
				ASSERT_THAT(IsTrue(Say() == LastNightsCaption, *Where));

				ClearFarm();
				MoveTo(YearStart + 27);
				PlantAtRisk(27);
				PlantLost();
				ASSERT_THAT(IsTrue(Say() == NAME_None, *Where));
			}
		}

		TEST_METHOD(CropCaptionsFollowTheCaptionOrder)
		{
			// At risk beats the first harvest.
			StartOverWithTopicsOpen();
			MoveTo(22);
			PlantAtRisk(22);
			Milestones->Reach(VestigeGameplayTags::Milestone_Farm_Harvested);
			ASSERT_THAT(IsTrue(Say() == AtRiskCaption));

			// The first harvest and the first mutated crop beat lost.
			// A day each: the talk component remembers a day's milestones in memory, which starting over doesn't clear.
			for (const bool bMutated : {false, true})
			{
				StartOverWithTopicsOpen();
				MoveTo(bMutated ? 24 : 23);
				PlantLost();
				Milestones->Reach(
					bMutated ? VestigeGameplayTags::Milestone_Farm_HarvestedMutated : VestigeGameplayTags::Milestone_Farm_Harvested);
				ASSERT_THAT(IsTrue(Say() == (bMutated ? FName(TEXT("Hob.Passing.Bloom")) : FName(TEXT("Hob.Passing.Harvest")))));
			}

			// Lost beats the late hour.
			StartOver();
			MoveTo(25, 25.f);
			PlantLost();
			ASSERT_THAT(IsTrue(Say() == LostCaption));
		}

		TEST_METHOD(ACaptionIsSkippedOnTheDayItsTalkWasHeard)
		{
			MoveTo(22);
			PlantAtRisk(22);
			ASSERT_THAT(IsTrue(TalkKey() == AtRiskTalk1));
			ASSERT_THAT(IsTrue(Say() == NAME_None));

			ClearFarm();
			MoveTo(23);
			PlantAtRisk(23);
			ASSERT_THAT(IsTrue(Say() == AtRiskCaption));
		}

		TEST_METHOD(TheLostCaptionIsSkippedForTheSeasonAfterItsTalk)
		{
			MoveTo(22);
			PlantLost();
			ASSERT_THAT(IsTrue(TalkKey() == LostTalk));
			for (int32 Day = 22; Day <= 27; ++Day)
			{
				MoveTo(Day);
				ASSERT_THAT(IsTrue(Say() == NAME_None, *FString::Printf(TEXT("day %d"), Day)));
			}

			MoveTo(YearDays() + 22);
			ClearFarm();
			PlantLost();
			ASSERT_THAT(IsTrue(Say() == LostCaption));
		}

		TEST_METHOD(TheTalkMayFollowItsCaptionTheSameDay)
		{
			MoveTo(22);
			PlantAtRisk(22);
			ASSERT_THAT(IsTrue(Say() == AtRiskCaption));
			ASSERT_THAT(IsTrue(TalkKey() == AtRiskTalk1));

			StartOver();
			MoveTo(23);
			PlantLost();
			ASSERT_THAT(IsTrue(Say() == LostCaption));
			ASSERT_THAT(IsTrue(TalkKey() == LostTalk));
		}

		// ---- The talks ----

		TEST_METHOD(TheAtRiskTalksAlternateAtLeastThreeDaysApart)
		{
			const TPair<int32, FName> Expected[] = {
				{22, AtRiskTalk1}, {23, NAME_None}, {24, NAME_None}, {25, AtRiskTalk2}, {26, NAME_None}};
			for (const TPair<int32, FName>& Step : Expected)
			{
				ClearFarm();
				MoveTo(Step.Key);
				PlantAtRisk(Step.Key);
				const FName Key = TalkKey();
				const FString Where = FString::Printf(TEXT("day %d said %s"), Step.Key, *Key.ToString());
				ASSERT_THAT(IsTrue(Step.Value.IsNone() ? !IsCropLine(Key) : Key == Step.Value, *Where));
			}

			// Next spring starts with the first text again.
			ClearFarm();
			MoveTo(YearDays() + 22);
			PlantAtRisk(22);
			ASSERT_THAT(IsTrue(TalkKey() == AtRiskTalk1));
		}

		TEST_METHOD(OnDay27OnlyTheFirstAtRiskTextPlaysAndKeepsTheSpacing)
		{
			// The day the last at-risk talk was given, 0 for none this season.
			for (const int32 LastTalk : {0, 22, 23, 24, 25, 26})
			{
				StartOver();
				if (LastTalk > 0)
				{
					SetFlag(TEXT("Crops.AtRiskTold"), LastTalk);
				}
				MoveTo(27);
				PlantAtRisk(27);

				const FName Key = TalkKey();
				const bool bPlays = LastTalk <= 24;
				ASSERT_THAT(IsTrue(bPlays ? Key == AtRiskTalk1 : !IsCropLine(Key),
					*FString::Printf(TEXT("last talk %d said %s"), LastTalk, *Key.ToString())));
			}
		}

		TEST_METHOD(TheLostTalkComesOnceASeason)
		{
			MoveTo(22);
			PlantLost();
			ASSERT_THAT(IsTrue(TalkKey() == LostTalk));
			for (int32 Day = 22; Day <= 27; ++Day)
			{
				MoveTo(Day);
				ASSERT_THAT(IsFalse(IsCropLine(TalkKey()), *FString::Printf(TEXT("day %d"), Day)));
			}

			MoveTo(YearDays() + 22);
			ClearFarm();
			PlantLost();
			ASSERT_THAT(IsTrue(TalkKey() == LostTalk));
		}

		TEST_METHOD(AtRiskGoesBeforeLost)
		{
			MoveTo(22);
			PlantAtRisk(22);
			PlantLost();

			ASSERT_THAT(IsTrue(TalkKey() == AtRiskTalk1));
			ASSERT_THAT(IsTrue(TalkKey() == LostTalk));
			ASSERT_THAT(IsFalse(IsCropLine(TalkKey())));
		}

		TEST_METHOD(CropTalksWaitForTopicsAndWateredLinesAndReplaceGreetings)
		{
			// A topic first, and the crop talk at the day's next one.
			Relationships->StartNewGame();
			Relationships->RecordTalk(HobId(), 1);
			MoveTo(22);
			PlantAtRisk(22);
			ASSERT_THAT(IsTrue(TalkKey().ToString().StartsWith(TEXT("Hob.Topic."))));
			ASSERT_THAT(IsTrue(TalkKey() == AtRiskTalk1));

			// The morning's watered line first.
			StartOver();
			MoveTo(22);
			PlantAtRisk(22);
			SetFlag(TEXT("Helped.Watering"), 22);
			ASSERT_THAT(IsTrue(TalkKey().ToString().StartsWith(TEXT("Hob.Watered."))));
			ASSERT_THAT(IsTrue(TalkKey() == AtRiskTalk1));

			// Without them the crop talk takes the greeting's place, and after it the greetings are back.
			StartOver();
			MoveTo(22);
			PlantAtRisk(22);
			ASSERT_THAT(IsTrue(TalkKey() == AtRiskTalk1));
			ASSERT_THAT(IsFalse(IsCropLine(TalkKey())));
		}

		TEST_METHOD(NoCropLineBeforeMeetingHob)
		{
			Relationships->StartNewGame();
			MoveTo(22);
			PlantAtRisk(22);
			PlantLost();

			ASSERT_THAT(IsTrue(Say() == NAME_None));
			ASSERT_THAT(IsTrue(TalkKey() == TEXT("Hob.Meet.010")));
		}

		TEST_METHOD(NoCropTalkGivesTrustOrReplies)
		{
			MoveTo(22);
			PlantAtRisk(22);
			PlantLost();
			const int32 TrustBefore = Relationships->GetTrust(*Hob);

			for (const FName Expected : {AtRiskTalk1, LostTalk})
			{
				ASSERT_THAT(IsTrue(Talk->StartConversation(*HobActor, *Hob)));
				ASSERT_THAT(IsTrue(GetTableKey(Talk->GetLineText()) == Expected));
				ASSERT_THAT(IsTrue(Talk->IsLastLine()));
				ASSERT_THAT(IsTrue(Talk->GetChoiceTexts().IsEmpty()));
				Talk->Advance();
				ASSERT_THAT(IsFalse(Talk->IsInConversation()));
			}

			ASSERT_THAT(IsTrue(Relationships->GetTrust(*Hob) == TrustBefore));
		}

		TEST_METHOD(HobAlwaysHasOneTopTalkWithCropsAtRisk)
		{
			const FName ToldFlags[] = {NAME_None, TEXT("Crops.AtRiskTold"), TEXT("Crops.LostTold")};
			for (int32 Day = 22; Day <= 27; ++Day)
			{
				for (const int32 AtRisk : {0, 1})
				{
					for (const int32 Lost : {0, 1})
					{
						for (const FName Told : ToldFlags)
						{
							for (int32 ToldDay = 22; ToldDay <= Day; ++ToldDay)
							{
								FVestigeDialogueContext Context;
								Context.Speaker = Hob;
								Context.Day = Day;
								Context.TimeOfDay = 9.f;
								Context.bHasMet = true;
								Context.Season = Clock->GetCalendar().GetDate(Day).Season;
								Context.DayOfSeason = Day;
								Context.CropsAtRisk = AtRisk;
								Context.CropsLost = Lost;
								if (!Told.IsNone())
								{
									Context.FlagDays.Add(Flag(*Told.ToString()), ToldDay);
								}
								for (const int32 TalksToday : {0, 1})
								{
									Context.TalksToday = TalksToday;
									const TArray<const UVestigeDialogueData*> Talks = FindMatching(Context, EVestigeDialogueDelivery::Talk);
									const FString Where = FString::Printf(TEXT("day %d, %d/%d, %s on %d, talks %d"), Day, AtRisk, Lost,
										*Told.ToString(), ToldDay, TalksToday);
									ASSERT_THAT(IsFalse(Talks.IsEmpty(), *Where));
									ASSERT_THAT(IsFalse(Talks.Num() > 1 && Talks[0]->GetPriority() == Talks[1]->GetPriority(), *Where));
								}
								const TArray<const UVestigeDialogueData*> Captions =
									FindMatching(Context, EVestigeDialogueDelivery::Passing);
								ASSERT_THAT(IsFalse(Captions.Num() > 1 && Captions[0]->GetPriority() == Captions[1]->GetPriority()));
							}
						}
					}
				}
			}
		}
	};
}

#endif
