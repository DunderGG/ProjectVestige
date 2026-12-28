// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Content/VestigeShopData.h"
#include "GameFramework/Actor.h"
#include "Interaction/VestigeInteractable.h"
#include "FarmShopDispenser.generated.h"

class UBoxComponent;
class UFarmCropData;
class USpotLightComponent;
class UStaticMeshComponent;
class UVestigeItemData;
struct FVestigeCalendar;

/**
 * A dispenser on the farm: the place the player buys what one shop sells, one per press. It shows one of the shop's offers at a time,
 * with the item in its window, and steps through them. It offers "Buy Turnip Seeds (10)" to anyone with a bag and a purse, buys
 * through VestigeShop::Buy and tells the player how it went. It is not the stock, which is the shop's data asset, nor the buying
 * rule. Its one state is which offer it shows, kept while the map is loaded and never saved. BP_ShopDispenser_Seeds and
 * BP_ShopDispenser_Machines (Content/Vestige/Blueprints) set the shop and the cabinet's mesh; this class names no content.
 * Systems.md, section 26.
 */
UCLASS(Blueprintable)
class AFarmShopDispenser : public AActor, public IVestigeInteractable
{
	GENERATED_BODY()

public:
	AFarmShopDispenser();

	/** The action name of the dispenser's one option. */
	static const FName BuyAction;

	const FPrimaryAssetId& GetShopId() const { return ShopId; }

	/** The item on offer now, or an invalid ID when the dispenser sells nothing. */
	FPrimaryAssetId GetItemId() const;

	/**
	 * The uniform scale that shows an item with these mesh bounds (cm, relative to its origin) as large as fits the window, at most
	 * 1.25. The item stands on its origin: what is below it sinks into the window's base and doesn't count.
	 */
	static float GetDisplayScale(const FBox& ItemBounds);

	/**
	 * When the crop grows and how long it takes, for the target card: "Grows in spring and summer. 10 days to ripen.", or "Grows all
	 * year. ..." for a crop of every season. The seasons are Calendar's, in its order. A crop whose seeds are refused on clean soil
	 * starts with "Only in contaminated soil."
	 */
	static FText FormatGrowingLine(const UFarmCropData& Crop, const FVestigeCalendar& Calendar);

#if WITH_DEV_AUTOMATION_TESTS
	/** For tests only, before BeginPlay (a deferred spawn). Dispensers get their shop on their Blueprint. */
	void SetShopForTests(const FPrimaryAssetId& InShopId) { ShopId = InShopId; }
#endif

	virtual void GetInteractionOptions_Implementation(AActor* Interactor, TArray<FVestigeInteractionOption>& OutOptions) const override;
	virtual void GetTargetCardInfo_Implementation(
		AActor* Interactor, const FVestigeInteractionOption& Option, FText& OutName, FText& OutDetails) const override;
	virtual void Interact_Implementation(AActor* Interactor, const FVestigeInteractionOption& Option) override;

	/** Shows the next or previous offer, wrapping at both ends. Does nothing with fewer than two offers. */
	virtual void Step_Implementation(AActor* Interactor, int32 Direction) override;

protected:
	/** Finds the shop and the offers it can sell, once, and shows the first: the data doesn't change while the game runs. */
	virtual void BeginPlay() override;

private:
	/** Whether an offer is shown. Until BeginPlay, and when it found nothing to sell, the dispenser offers nothing. */
	bool HasOffer() const { return Item != nullptr; }

	/** Shows the offer at Index of Offers: its item, prompt, growing line and mesh in the window. Only on BeginPlay and a step. */
	void ShowOffer(int32 Index);

	/** The cabinet, which the player walks around. No mesh in C++: each Blueprint sets its brand's. */
	UPROPERTY(VisibleAnywhere, Category = "Interaction")
	TObjectPtr<UStaticMeshComponent> DispenserMesh;

	/** The item on offer, standing in the cabinet's window: a seed's ripe crop or a placeable's mesh. No mesh when it has none. */
	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TObjectPtr<UStaticMeshComponent> DisplayItem;

	/** The lamp in the top of the window that lights the item, by day and at night. It reaches neither the ground nor a neighbour. */
	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TObjectPtr<USpotLightComponent> WindowLight;

	/**
	 * Where the dispenser can be used from: a box in front of the 0.9 m cabinet and as wide as it, on the interactables' collision
	 * channel, so neighbours on a 1 m pitch never overlap (Systems.md, section 26).
	 */
	UPROPERTY(VisibleAnywhere, Category = "Interaction")
	TObjectPtr<UBoxComponent> InteractionVolume;

	/** The shop whose offers this dispenser sells, all of them, in the shop's order. */
	UPROPERTY(EditDefaultsOnly, Category = "Shop", meta = (AllowPrivateAccess = "true", AllowedTypes = "VestigeShop"))
	FPrimaryAssetId ShopId;

	/** The shop's offers whose item the catalogue has, copied at BeginPlay. */
	TArray<FVestigeShopOffer> Offers;

	/** The offer shown, an index in Offers. */
	int32 OfferIndex = 0;

	/** The item of the offer shown; the content catalogue keeps it loaded. Null until BeginPlay, or when there is nothing to sell. */
	UPROPERTY(Transient)
	TObjectPtr<const UVestigeItemData> Item;

	/** What the prompt says about the offer shown. Built when it is shown: the scan asks five times a second. */
	FText BuyText;

	/** What the target card says about the seed shown. Empty for an item that isn't a seed. */
	FText GrowingLine;
};
