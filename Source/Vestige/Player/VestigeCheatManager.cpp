// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Player/VestigeCheatManager.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Characters/VestigeRelationshipComponent.h"
#include "Content/FarmCropData.h"
#include "Content/VestigeCharacterData.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Algo/AllOf.h"
#include "Core/VestigeLog.h"
#include "Core/VestigeMilestoneSubsystem.h"
#include "Engine/World.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmTargetingComponent.h"
#include "Farming/FarmTileState.h"
#include "Farming/VestigeRestComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagContainer.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Player/VestigePlayerCharacter.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Save/VestigeSaveSubsystem.h"
#include "Time/VestigeClockSubsystem.h"

namespace VestigeCheats
{
	/** The largest benchmark field side, so a typo can't spawn a million tiles. */
	constexpr int32 MaxBenchmarkFieldSize = 100;

	/** The columns after the growth days in a showcase row: ripe, ripe and mutated, withered. */
	constexpr int32 ShowcaseStateColumns = 3;

	constexpr int32 HoursPerDay = 24;

	/** A clock time typed as digits: up to two are the hour (19), three or four the hour and minutes (930, 1930). */
	constexpr int32 MaxHourDigits = 2;
	constexpr int32 MaxTimeDigits = 4;
	constexpr int32 HourMinuteSplit = 100;

	/** Half a game minute, in hours. */
	constexpr float HalfMinuteHours = 0.5f / VestigeClock::MinutesPerHour;

	/** Reads "1930" (19:30), "930" (09:30) or "19" (19:00) as hours since midnight, up to 24:00. False for anything else. */
	bool ParseClockTime(const FString& Text, float& OutHours)
	{
		const bool bAllDigits = Algo::AllOf(Text,
			[](TCHAR Character)
			{
				return FChar::IsDigit(Character);
			});
		if (Text.IsEmpty() || Text.Len() > MaxTimeDigits || !bAllDigits)
		{
			return false;
		}

		const int32 Number = FCString::Atoi(*Text);
		const bool bHasMinutes = Text.Len() > MaxHourDigits;
		const int32 Hours = bHasMinutes ? Number / HourMinuteSplit : Number;
		const int32 Minutes = bHasMinutes ? Number % HourMinuteSplit : 0;
		const int32 TotalMinutes = Hours * VestigeClock::MinutesPerHour + Minutes;
		if (Minutes >= VestigeClock::MinutesPerHour || TotalMinutes > HoursPerDay * VestigeClock::MinutesPerHour)
		{
			return false;
		}
		OutHours = static_cast<float>(TotalMinutes) / VestigeClock::MinutesPerHour;
		return true;
	}
}

void UVestigeCheatManager::NewGame()
{
	UVestigeSaveSubsystem* Saves = UVestigeSaveSubsystem::Get(GetWorld());
	if (!Saves)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There is no save subsystem to start a new game with.");
		return;
	}
	Saves->StartNewGame();
}

void UVestigeCheatManager::SkipDay()
{
	UVestigeRestComponent* Rest = UVestigeRestComponent::Find(GetOuterAPlayerController()->PlayerState);
	if (!Rest)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "The player has no rest component to sleep.");
		return;
	}
	Rest->Sleep();
}

void UVestigeCheatManager::SkipToTime(const FString& Time)
{
	UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(GetWorld());
	if (!Clock)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There is no clock to run forward.");
		return;
	}

	float Hours = 0.f;
	if (!VestigeCheats::ParseClockTime(Time, Hours))
	{
		VESTIGE_LOG(this, LogVestige, Warning, "Give the time as digits, 1930 for 19:30, not {Time}.", Time);
		return;
	}

	// The clock counts on past midnight (25 is 01:00), and the day starts in the morning, so earlier hours are tonight's.
	const float TimeOfDay = Hours < Clock->GetDayStartHour() ? Hours + VestigeCheats::HoursPerDay : Hours;

	// Land inside the typed minute: in float hours a time such as 00:10 falls just short of it, and the clock would stop a
	// minute early, before that minute's events.
	if (!Clock->AdvanceTo(TimeOfDay + VestigeCheats::HalfMinuteHours))
	{
		VESTIGE_LOG(this, LogVestige, Warning, "The clock only runs forward and stops at the day's end; {Time} isn't later today.", Time);
	}
}

void UVestigeCheatManager::BenchmarkField(int32 FieldSize, FName CropId)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeCheatManager::BenchmarkField);

	if (FieldSize < 1 || FieldSize > VestigeCheats::MaxBenchmarkFieldSize)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "The field size must be from 1 to {Max}, not {Size}.", VestigeCheats::MaxBenchmarkFieldSize,
			FieldSize);
		return;
	}

	AFarmGrid* Grid = AFarmGrid::Find(GetWorld());
	if (!Grid || !Grid->GetField())
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There is no farm grid with a field to fill.");
		return;
	}

	const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(GetWorld());
	const UFarmCropData* Crop = Catalog ? Catalog->Find<UFarmCropData>(FPrimaryAssetId(UFarmCropData::AssetType, CropId)) : nullptr;
	if (!Crop)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There is no crop {CropId}.", CropId);
		return;
	}

	Grid->Resize(FIntPoint(FieldSize));

	// The field puts each tile into this state the way it restores a save, so the field follows the tiles' own rules.
	TArray<FFarmTileSaveData> RipeTiles;
	RipeTiles.Reserve(FieldSize * FieldSize);
	for (int32 Y = 0; Y < FieldSize; ++Y)
	{
		for (int32 X = 0; X < FieldSize; ++X)
		{
			FFarmTileSaveData& Tile = RipeTiles.AddDefaulted_GetRef();
			Tile.Coordinates = FIntPoint(X, Y);
			Tile.State = EFarmTileState::Planted;
			Tile.GrowthDays = Crop->GetDaysToMature();
			Tile.CropId = CropId;
		}
	}

	TMap<FName, const UFarmCropData*> Crops;
	Crops.Add(CropId, Crop);
	Grid->GetField()->RestoreTilesFromSaveData(RipeTiles, Crops);
}

void UVestigeCheatManager::CropShowcase()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeCheatManager::CropShowcase);

	AFarmGrid* Grid = AFarmGrid::Find(GetWorld());
	if (!Grid || !Grid->GetField())
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There is no farm grid with a field to fill.");
		return;
	}

	const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(GetWorld());
	TArray<const UVestigeContentData*> Content;
	if (Catalog)
	{
		Catalog->FindAll(UFarmCropData::AssetType, Content);
	}

	// One row per crop with a grass row between, so a tall crop doesn't hide the next. The widest crop sets the width.
	TArray<const UFarmCropData*> CropList;
	TMap<FName, const UFarmCropData*> Crops;
	int32 Width = 0;
	for (const UVestigeContentData* Data : Content)
	{
		const UFarmCropData* Crop = Cast<UFarmCropData>(Data);
		if (Crop)
		{
			CropList.Add(Crop);
			Crops.Add(Crop->GetContentId(), Crop);
			Width = FMath::Max(Width, Crop->GetDaysToMature() + VestigeCheats::ShowcaseStateColumns);
		}
	}
	if (CropList.IsEmpty())
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There are no crops to show.");
		return;
	}
	const int32 Height = CropList.Num() * 2 - 1;

	// Every tile of the new size is written, grass included, because resizing keeps the old tiles where the sizes overlap.
	TArray<FFarmTileSaveData> Tiles;
	Tiles.Reserve(Width * Height);
	for (int32 Y = 0; Y < Height; ++Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			Tiles.AddDefaulted_GetRef().Coordinates = FIntPoint(X, Y);
		}
	}

	int32 Row = 0;
	const int32 WaterLevel = Grid->GetField()->GetWaterRules().MaxLevel;
	for (const UFarmCropData* Crop : CropList)
	{
		const int32 Mature = Crop->GetDaysToMature();
		const int32 MutatedColumn = Mature + 1;
		const int32 WitheredColumn = Mature + 2;
		for (int32 Column = 0; Column < Mature + VestigeCheats::ShowcaseStateColumns; ++Column)
		{
			FFarmTileSaveData& Tile = Tiles[Row * Width + Column];
			Tile.State = Column == WitheredColumn ? EFarmTileState::Withered : EFarmTileState::Planted;
			Tile.WaterLevel = WaterLevel;
			Tile.GrowthDays = FMath::Min(Column, Mature);
			Tile.CropId = Crop->GetContentId();
			Tile.bMutated = Column == MutatedColumn;
		}
		Row += 2;
	}

	Grid->Resize(FIntPoint(Width, Height));
	Grid->GetField()->RestoreTilesFromSaveData(Tiles, Crops);
}

void UVestigeCheatManager::SetDay(int32 Day)
{
	UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(GetWorld());
	if (!Clock)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There is no clock to set the day of.");
		return;
	}
	if (!Clock->JumpToDay(Day))
	{
		VESTIGE_LOG(this, LogVestige, Warning, "Give the day count from 1, for example SetDay 25, not {Day}.", Day);
	}
}

void UVestigeCheatManager::SetTileContamination(int32 X, int32 Y, int32 Level)
{
	const FIntPoint Tile(X, Y);
	UFarmField* Field = FindFieldWithTile(Tile);
	if (!Field)
	{
		return;
	}
	if (!Field->SetContamination(Tile, Level))
	{
		VESTIGE_LOG(this, LogVestige, Log, "Tile {Tile} already has contamination {Level}.", Tile.ToString(),
			Field->GetTile(Tile)->GetContamination());
	}
}

void UVestigeCheatManager::WaterTile(int32 X, int32 Y)
{
	const FIntPoint Tile(X, Y);
	UFarmField* Field = FindFieldWithTile(Tile);
	if (!Field)
	{
		return;
	}
	if (!Field->Water(Tile))
	{
		VESTIGE_LOG(this, LogVestige, Log, "Tile {Tile} takes no more water, or none at all.", Tile.ToString());
	}
}

void UVestigeCheatManager::AddTrust(FName Character, int32 Amount)
{
	if (Amount < 1)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "Give a trust amount of 1 or more, for example AddTrust Base.Hob 7, not {Amount}.", Amount);
		return;
	}

	const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(GetWorld());
	const UVestigeCharacterData* Data =
		Catalog ? Catalog->Find<UVestigeCharacterData>(FPrimaryAssetId(UVestigeCharacterData::AssetType, Character)) : nullptr;
	if (!Data)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There is no character {Character}, for example Base.Hob.", Character.ToString());
		return;
	}

	const APlayerController* Controller = GetPlayerController();
	UVestigeRelationshipComponent* Relationships = Controller ? UVestigeRelationshipComponent::Find(Controller->PlayerState) : nullptr;
	if (!Relationships)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "The player has no relationship component to give trust to.");
		return;
	}
	Relationships->AddTrust(*Data, Amount);
}

void UVestigeCheatManager::ReachMilestone(FName Tag)
{
	const FGameplayTag Milestone = FGameplayTag::RequestGameplayTag(Tag, false);
	if (!Milestone.IsValid() || !Milestone.MatchesTag(VestigeGameplayTags::Milestone))
	{
		VESTIGE_LOG(
			this, LogVestige, Warning, "There is no milestone tag {Tag}, for example Vestige.Milestone.Farm.Cleaned.", Tag.ToString());
		return;
	}

	UVestigeMilestoneSubsystem* Milestones = UVestigeMilestoneSubsystem::Get(GetWorld());
	if (!Milestones)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There are no milestones in this world to reach {Tag}.", Tag.ToString());
		return;
	}
	if (!Milestones->Reach(Milestone))
	{
		VESTIGE_LOG(this, LogVestige, Log, "{Tag} was reached already.", Tag.ToString());
	}
}

void UVestigeCheatManager::AddItem(FName ItemId, int32 Count)
{
	if (Count < 1)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "Give a count of 1 or more, for example AddItem Base.TurnipSeeds 5, not {Count}.", Count);
		return;
	}

	const FPrimaryAssetId Id(UVestigeItemData::AssetType, ItemId);
	const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(GetWorld());
	if (!Catalog || !Catalog->Find<UVestigeItemData>(Id))
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There is no item {Item}, for example Base.TurnipSeeds.", ItemId.ToString());
		return;
	}

	const APlayerController* Controller = GetPlayerController();
	UVestigeInventoryComponent* Inventory = Controller ? UVestigeInventoryComponent::FindForPawn(Controller->GetPawn()) : nullptr;
	if (!Inventory)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "The player has no inventory to add {Item} to.", ItemId.ToString());
		return;
	}
	if (!Inventory->AddItem(Id, Count))
	{
		VESTIGE_LOG(this, LogVestige, Warning, "{Count} of {Item} don't fit in the bag.", Count, ItemId.ToString());
	}
}

void UVestigeCheatManager::OpenBag()
{
	const APlayerController* Controller = GetPlayerController();
	AVestigePlayerCharacter* Farmer = Controller ? Cast<AVestigePlayerCharacter>(Controller->GetPawn()) : nullptr;
	if (!Farmer)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "There is no farmer to open the bag for.");
		return;
	}
	Farmer->RequestBag();
}

UFarmField* UVestigeCheatManager::FindFieldWithTile(const FIntPoint& Tile) const
{
	const APlayerController* Controller = GetPlayerController();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	const UFarmTargetingComponent* Targeting = Pawn ? Pawn->FindComponentByClass<UFarmTargetingComponent>() : nullptr;
	const AFarmGrid* Grid = Targeting ? Targeting->GetGrid() : nullptr;
	UFarmField* Field = Grid ? Grid->GetField() : nullptr;
	if (!Field)
	{
		VESTIGE_LOG(this, LogVestige, Warning, "The player has no farm grid with a field to set a tile of.");
		return nullptr;
	}
	if (!Field->Contains(Tile))
	{
		VESTIGE_LOG(this, LogVestige, Warning, "Tile {Tile} is outside field {FieldId}, which is {Size} tiles.", Tile.ToString(),
			Field->GetFieldId(), Field->GetSize().ToString());
		return nullptr;
	}
	return Field;
}
