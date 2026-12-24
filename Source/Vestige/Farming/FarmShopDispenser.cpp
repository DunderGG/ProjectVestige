// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Farming/FarmShopDispenser.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Content/FarmCropData.h"
#include "Content/FarmPlaceableFragment.h"
#include "Content/FarmSeedFragment.h"
#include "Content/VestigeCalendar.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Farming/FarmLog.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeShop.h"
#include "Inventory/VestigeWalletComponent.h"
#include "Time/VestigeClockSubsystem.h"

#define LOCTEXT_NAMESPACE "FarmShopDispenser"

namespace FarmShopDispenserInteraction
{
	/**
	 * Half the size of the box the dispenser is used from, and where it is: up to the cabinet's 1.5 m. Sized for a 0.9 by 0.9 m
	 * cabinet with its pivot on the floor at its centre: 55 cm to the front and back, so a farmer against the front never stands
	 * inside it, and 45 to the sides, the cabinet's own width, so neighbours on a 1 m pitch don't overlap (Systems.md, section 26).
	 * A change to the hull (UCX_<Mesh>_00) re-checks these numbers.
	 */
	const FVector Extent(55.f, 45.f, 75.f);
	const FVector Location(0.f, 0.f, 75.f);

	/** How many a press buys (GameDesign.md, section 9). */
	constexpr int32 CountPerPress = 1;
}

/** The cabinet's window, in cm relative to its mesh, as Art/Blender/make_shop_dispenser.py builds it for both brands. */
namespace FarmShopDispenserWindow
{
	/** Where the shown item's origin goes: the floor of the window. */
	const FVector Floor(17.f, 0.f, 71.5f);

	/** The box a shown item must fit: depth, width, and height above the floor. */
	const FVector Size(44.f, 58.f, 29.f);

	/** A small item is shown at most this much larger than in the field, since the window is seen from further away. */
	constexpr double MaxScale = 1.25;

	/** The mesh that shows Item in the window: a seed's ripe crop, a placeable's placed mesh, or nullptr. Never loads. */
	UStaticMesh* FindDisplayMesh(const UVestigeItemData& Item, const UFarmCropData* Crop)
	{
		if (Crop)
		{
			return Crop->GetGrowthLook(Crop->GetDaysToMature()).Mesh;
		}
		const UFarmPlaceableFragment* Placeable = Item.FindFragment<UFarmPlaceableFragment>();
		return Placeable ? Placeable->GetLoadedMesh() : nullptr;
	}
}

namespace FarmShopDispenserText
{
	/** Names as they are listed in a sentence: "spring", "spring and summer", "spring, summer and autumn". */
	FText JoinInSentence(TArray<FText> Names)
	{
		if (Names.Num() < 2)
		{
			return Names.IsEmpty() ? FText::GetEmpty() : Names[0];
		}
		const FText LastName = Names.Pop();
		return FText::FormatNamed(LOCTEXT("SeasonList", "{Seasons} and {LastSeason}"), TEXT("Seasons"),
			FText::Join(LOCTEXT("SeasonSeparator", ", "), Names), TEXT("LastSeason"), LastName);
	}
}

const FName AFarmShopDispenser::BuyAction(TEXT("Buy"));

AFarmShopDispenser::AFarmShopDispenser()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// Keeps its default blocking collision, so the farmer walks around the cabinet rather than through it.
	DispenserMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DispenserMesh"));
	DispenserMesh->SetupAttachment(RootComponent);
	DispenserMesh->SetGenerateOverlapEvents(false);

	// Movable, because a static component refuses a new mesh once play has begun.
	DisplayItem = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DisplayItem"));
	DisplayItem->SetupAttachment(DispenserMesh);
	DisplayItem->SetRelativeLocation(FarmShopDispenserWindow::Floor);
	DisplayItem->SetMobility(EComponentMobility::Movable);
	DisplayItem->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DisplayItem->SetGenerateOverlapEvents(false);
	DisplayItem->SetCanEverAffectNavigation(false);
	DisplayItem->SetCastShadow(false);

	// Only found by the interaction component's query, which needs no overlap events.
	InteractionVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionVolume"));
	InteractionVolume->SetupAttachment(RootComponent);
	InteractionVolume->SetBoxExtent(FarmShopDispenserInteraction::Extent);
	InteractionVolume->SetRelativeLocation(FarmShopDispenserInteraction::Location);
	InteractionVolume->SetCollisionProfileName(VestigeInteraction::CollisionProfile);
	InteractionVolume->SetGenerateOverlapEvents(false);
	InteractionVolume->SetCanEverAffectNavigation(false);
}

void AFarmShopDispenser::BeginPlay()
{
	Super::BeginPlay();

	const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(GetWorld());
	if (const UVestigeShopData* Shop = Catalog ? Catalog->Find<UVestigeShopData>(ShopId) : nullptr)
	{
		Offers.Reserve(Shop->GetOffers().Num());
		for (const FVestigeShopOffer& ShopOffer : Shop->GetOffers())
		{
			if (Catalog->Find<UVestigeItemData>(ShopOffer.ItemId))
			{
				Offers.Add(ShopOffer);
				continue;
			}
			VESTIGE_LOG(this, LogFarm, Warning, "The shop {ShopId} offers the unknown item {ItemId}, which is left out.", ShopId.ToString(),
				ShopOffer.ItemId.ToString());
		}
	}
	if (Offers.IsEmpty())
	{
		VESTIGE_LOG(this, LogFarm, Warning, "The shop {ShopId} is unknown or has nothing to offer, so the dispenser sells nothing.",
			ShopId.ToString());
		return;
	}
	ShowOffer(0);
}

FPrimaryAssetId AFarmShopDispenser::GetItemId() const
{
	return Offers.IsValidIndex(OfferIndex) ? Offers[OfferIndex].ItemId : FPrimaryAssetId();
}

float AFarmShopDispenser::GetDisplayScale(const FBox& ItemBounds)
{
	// The origin stands in the middle of the window's floor, so depth and width are twice the furthest reach from it.
	const FVector Reach(2.0 * FMath::Max(FMath::Abs(ItemBounds.Min.X), FMath::Abs(ItemBounds.Max.X)),
		2.0 * FMath::Max(FMath::Abs(ItemBounds.Min.Y), FMath::Abs(ItemBounds.Max.Y)), ItemBounds.Max.Z);
	double Scale = FarmShopDispenserWindow::MaxScale;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		if (Reach[Axis] > 0.0)
		{
			Scale = FMath::Min(Scale, FarmShopDispenserWindow::Size[Axis] / Reach[Axis]);
		}
	}
	return static_cast<float>(Scale);
}

FText AFarmShopDispenser::FormatGrowingLine(const UFarmCropData& Crop, const FVestigeCalendar& Calendar)
{
	TArray<FText> SeasonNames;
	for (const FVestigeSeason& Season : Calendar.GetSeasons())
	{
		if (Crop.GrowsIn(Season.Tag, Calendar))
		{
			SeasonNames.Add(Season.NameInSentence);
		}
	}

	const FText Days = FText::AsNumber(Crop.GetDaysToMature());
	if (SeasonNames.Num() == Calendar.GetSeasons().Num())
	{
		return FText::FormatNamed(
			LOCTEXT("GrowsAllYear", "Grows all year. {Days}\u00A0{Days}|plural(one=day,other=days) to ripen."), TEXT("Days"), Days);
	}
	return FText::FormatNamed(LOCTEXT("GrowsInSeasons", "Grows in {Seasons}. {Days}\u00A0{Days}|plural(one=day,other=days) to ripen."),
		TEXT("Seasons"), FarmShopDispenserText::JoinInSentence(MoveTemp(SeasonNames)), TEXT("Days"), Days);
}

void AFarmShopDispenser::ShowOffer(int32 Index)
{
	const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(GetWorld());
	const UVestigeItemData* NewItem = Catalog ? Catalog->Find<UVestigeItemData>(Offers[Index].ItemId) : nullptr;
	if (!NewItem)
	{
		return;
	}

	OfferIndex = Index;
	Item = NewItem;
	BuyText = FText::Format(LOCTEXT("Buy", "Buy {Item} ({Price})"),
		FFormatNamedArguments{
			{TEXT("Item"), Item->GetDisplayName()},
			{TEXT("Price"), FText::AsNumber(Offers[Index].Price)},
		});

	const UFarmCropData* Crop = UFarmSeedFragment::FindCropOf(Item, Catalog);
	const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(GetWorld());
	GrowingLine = Crop && Clock ? FormatGrowingLine(*Crop, Clock->GetCalendar()) : FText::GetEmpty();

	UStaticMesh* DisplayMesh = FarmShopDispenserWindow::FindDisplayMesh(*Item, Crop);
	DisplayItem->SetStaticMesh(DisplayMesh);
	if (DisplayMesh)
	{
		DisplayItem->SetRelativeScale3D(FVector(GetDisplayScale(DisplayMesh->GetBoundingBox())));
	}
}

void AFarmShopDispenser::GetInteractionOptions_Implementation(AActor* Interactor, TArray<FVestigeInteractionOption>& OutOptions) const
{
	// Offered whatever the purse and the bag hold, so a press tells the player why nothing is bought.
	if (!HasOffer() || !UVestigeInventoryComponent::FindForPawn(Interactor) || !UVestigeWalletComponent::FindForPawn(Interactor))
	{
		return;
	}

	FVestigeInteractionOption& BuyOption = OutOptions.AddDefaulted_GetRef();
	BuyOption.Text = BuyText;
	BuyOption.Action = BuyAction;
	BuyOption.ItemId = GetItemId();
	if (Offers.Num() > 1)
	{
		BuyOption.StepText = LOCTEXT("Change", "Change");
	}
}

void AFarmShopDispenser::Step_Implementation(AActor* Interactor, int32 Direction)
{
	const int32 OfferCount = Offers.Num();
	if (OfferCount > 1)
	{
		ShowOffer((OfferIndex + Direction % OfferCount + OfferCount) % OfferCount);
	}
}

void AFarmShopDispenser::Interact_Implementation(AActor* Interactor, const FVestigeInteractionOption& Option)
{
	if (Option.Action != BuyAction || !HasOffer())
	{
		return;
	}

	UVestigeInventoryComponent* Inventory = UVestigeInventoryComponent::FindForPawn(Interactor);
	UVestigeWalletComponent* Wallet = UVestigeWalletComponent::FindForPawn(Interactor);
	if (!Inventory || !Wallet)
	{
		return;
	}

	const FVestigeShopOffer& Offer = Offers[OfferIndex];
	const int32 Count = FarmShopDispenserInteraction::CountPerPress;
	const int32 Cost = Offer.Price * Count;
	bool bStartedBagStack = false;
	switch (VestigeShop::Buy(*Inventory, *Wallet, Offer, Count, &bStartedBagStack))
	{
	case EVestigeBuyResult::Bought:
	{
		FFormatNamedArguments Values;
		Values.Add(TEXT("Item"), Item->GetDisplayName());
		Values.Add(TEXT("Count"), Count);
		Values.Add(TEXT("Price"), Cost);
		// A buy that started a stack in the bag rows says so in its own message, so the player gets one line, not two.
		UVestigeFeedbackSubsystem::Report(GetWorld(),
			bStartedBagStack ? VestigeGameplayTags::Feedback_Shop_BoughtIntoBag : VestigeGameplayTags::Feedback_Shop_Bought,
			MoveTemp(Values));
		return;
	}
	case EVestigeBuyResult::NoRoom:
		UVestigeFeedbackSubsystem::Report(GetWorld(), VestigeGameplayTags::Feedback_Inventory_Full);
		return;
	case EVestigeBuyResult::NotEnoughMoney:
	{
		FFormatNamedArguments Values;
		Values.Add(TEXT("Price"), Cost);
		UVestigeFeedbackSubsystem::Report(GetWorld(), VestigeGameplayTags::Feedback_Shop_NotEnoughMoney, MoveTemp(Values));
		return;
	}
	case EVestigeBuyResult::InvalidOffer:
		// Data validation refuses such an offer; the player has nothing to act on.
		return;
	}
}

void AFarmShopDispenser::GetTargetCardInfo_Implementation(
	AActor* Interactor, const FVestigeInteractionOption& Option, FText& OutName, FText& OutDetails) const
{
	OutName = Item ? Item->GetDisplayName() : FText::GetEmpty();
	OutDetails = GrowingLine;
}

#undef LOCTEXT_NAMESPACE
