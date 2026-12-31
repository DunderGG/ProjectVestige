// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNode_SequencePlayer.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/Skeleton.h"
#include "AssetCompilingManager.h"
#include "Components/ActorTestSpawner.h"
#include "Components/SkeletalMeshComponent.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeToolData.h"
#include "CQTest.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Player/VestigePlayerCharacter.h"
#include "Tests/VestigeTestInstantTools.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigePlayerBodyTests
{
	const TCHAR* const FarmerClassPath = TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C");
	const TCHAR* const TemplateAnimClassPath = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C");

	/** The package an asset is in, or "None" without one. */
	FString GetPackageName(const UObject* Asset)
	{
		return Asset ? Asset->GetOutermost()->GetName() : FString(TEXT("None"));
	}

	/** What a reflected object property of Object refers to. The game doesn't link the hair plugin, so its hair is read this way. */
	UObject* ReadObject(const UObject& Object, const TCHAR* PropertyName)
	{
		const FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Object.GetClass(), PropertyName);
		return Property ? Property->GetObjectPropertyValue_InContainer(&Object) : nullptr;
	}

	/** The farmer's hair components. */
	TArray<USceneComponent*> FindGrooms(const AActor& Farmer)
	{
		const UClass* GroomClass = FindObject<UClass>(nullptr, TEXT("/Script/HairStrandsCore.GroomComponent"));
		TArray<USceneComponent*> Components;
		Farmer.GetComponents(Components);
		return Components.FilterByPredicate(
			[GroomClass](const USceneComponent* Component)
			{
				return GroomClass && Component->IsA(GroomClass);
			});
	}

	/** What the player sees and controls: the body, animations and hair BP_PlayerCharacter gives the farmer. */
	TEST_CLASS(PlayerBody, "Vestige")
	{
		FActorTestSpawner Spawner;

		/** The content catalogue lives in the game instance. */
		BEFORE_EACH() { Spawner.InitializeGameSubsystems(); }

		AVestigePlayerCharacter& SpawnFarmer()
		{
			UClass* FarmerClass = LoadClass<AVestigePlayerCharacter>(nullptr, FarmerClassPath);
			check(FarmerClass);
			// The groom and binding may still be building after the Blueprint loads them.
			FAssetCompilingManager::Get().FinishAllCompilation();
			return Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
		}

		TEST_METHOD(WearsTheFarmersMesh)
		{
			const USkeletalMeshComponent* Body = SpawnFarmer().GetMesh();
			const USkeletalMesh* Mesh = Body->GetSkeletalMeshAsset();
			ASSERT_THAT(IsNotNull(Mesh));

			ASSERT_THAT(AreEqual(GetPackageName(Mesh), FString(TEXT("/Game/Vestige/Characters/Farmer/SK_Farmer"))));
			ASSERT_THAT(AreEqual(GetPackageName(Mesh->GetSkeleton()), FString(TEXT("/Game/Characters/Mannequins/Meshes/SK_Mannequin"))));
			ASSERT_THAT(AreEqual(GetPackageName(Mesh->GetPhysicsAsset()), FString(TEXT("/Game/Characters/Mannequins/Rigs/PA_Mannequin"))));
			ASSERT_THAT(IsTrue(Body->GetRelativeScale3D().Equals(FVector(0.96), 0.001)));

			for (const TObjectPtr<UMaterialInterface>& Override : Body->OverrideMaterials)
			{
				ASSERT_THAT(IsTrue(Override == nullptr, TEXT("the Blueprint overrides one of her materials")));
			}
			ASSERT_THAT(IsFalse(Mesh->GetMaterials().IsEmpty()));
			for (const FSkeletalMaterial& Slot : Mesh->GetMaterials())
			{
				ASSERT_THAT(IsTrue(Slot.MaterialInterface != nullptr, *Slot.MaterialSlotName.ToString()));
			}
		}

		/** A child of the template's animation Blueprint, with her own standing pose in place of the mannequin's. */
		TEST_METHOD(KeepsTheTemplatesMoves)
		{
			const USkeletalMeshComponent* Body = SpawnFarmer().GetMesh();
			const UClass* TemplateClass = LoadClass<UAnimInstance>(nullptr, TemplateAnimClassPath);
			const UAnimInstance* Instance = Body->GetAnimInstance();
			ASSERT_THAT(IsNotNull(TemplateClass));
			ASSERT_THAT(IsNotNull(Instance));
			ASSERT_THAT(IsTrue(Instance->GetClass() != TemplateClass && Instance->GetClass()->IsChildOf(TemplateClass)));

			bool bHerIdlePlays = false;
			bool bTheMannequinsIdlePlays = false;
			// The nodes of the class she runs, the parent's included.
			for (TFieldIterator<FStructProperty> It(Instance->GetClass()); It; ++It)
			{
				if (!It->Struct->IsChildOf(FAnimNode_SequencePlayerBase::StaticStruct()))
				{
					continue;
				}
				const UAnimSequenceBase* Sequence = It->ContainerPtrToValuePtr<FAnimNode_SequencePlayerBase>(Instance)->GetSequence();
				bHerIdlePlays |= Sequence && Sequence->GetName() == TEXT("AS_Farmer_Idle");
				bTheMannequinsIdlePlays |= Sequence && Sequence->GetName() == TEXT("MM_Idle");
			}
			ASSERT_THAT(IsTrue(bHerIdlePlays, TEXT("no sequence player holds AS_Farmer_Idle")));
			ASSERT_THAT(IsFalse(bTheMannequinsIdlePlays, TEXT("a sequence player still holds MM_Idle")));
		}

		/** Montage_Play succeeds without the slot, so the test looks for the slot in the graph she runs. */
		TEST_METHOD(PlaysTheToolMontages)
		{
			constexpr float TickSeconds = 0.1f;
			USkeletalMeshComponent* Body = SpawnFarmer().GetMesh();
			// Nothing renders her in a test world.
			Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			UAnimInstance* Instance = Body->GetAnimInstance();
			ASSERT_THAT(IsNotNull(Instance));
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());

			for (const FName ToolName : FVestigeTestInstantTools::BaseToolIds)
			{
				const UVestigeToolData* Tool = Catalog->Find<UVestigeToolData>(FPrimaryAssetId(UVestigeToolData::AssetType, ToolName));
				ASSERT_THAT(IsNotNull(Tool, *ToolName.ToString()));
				UAnimMontage* Montage = Tool->GetUseMontage();
				ASSERT_THAT(IsNotNull(Montage, *ToolName.ToString()));
				ASSERT_THAT(IsTrue(Instance->Montage_Play(Montage) > 0.f, *ToolName.ToString()));

				// The update runs with the pose's refresh when it isn't done at the tick itself.
				Body->TickAnimation(TickSeconds, false);
				Body->RefreshBoneTransforms();

				ASSERT_THAT(IsTrue(Instance->GetSlotNodeGlobalWeight(TEXT("UpperBody")) > 0.f, *ToolName.ToString()));
				Instance->Montage_Stop(0.f);
			}
		}

		TEST_METHOD(HairIsBoundToItsBody)
		{
			const AVestigePlayerCharacter& Farmer = SpawnFarmer();

			const TArray<USceneComponent*> Grooms = FindGrooms(Farmer);
			ASSERT_THAT(AreEqual(Grooms.Num(), 1));
			const USceneComponent& Hair = *Grooms[0];
			ASSERT_THAT(IsTrue(Hair.IsVisible() && !Hair.bHiddenInGame));

			const UObject* Groom = ReadObject(Hair, TEXT("GroomAsset"));
			const UObject* Binding = ReadObject(Hair, TEXT("BindingAsset"));
			ASSERT_THAT(IsNotNull(Groom));
			ASSERT_THAT(IsNotNull(Binding));
			ASSERT_THAT(IsTrue(ReadObject(*Binding, TEXT("Groom")) == Groom, TEXT("the binding is for another groom")));
			ASSERT_THAT(IsTrue(ReadObject(*Binding, TEXT("TargetSkeletalMesh")) == Farmer.GetMesh()->GetSkeletalMeshAsset(),
				TEXT("the binding is for another mesh")));
			ASSERT_THAT(IsNotNull(ReadObject(Hair, TEXT("PhysicsAsset"))));
			// The engine sets this only when it accepts the binding. A refused one is just a warning, and the hair stays behind.
			ASSERT_THAT(IsTrue(
				ReadObject(Hair, TEXT("RegisteredMeshComponent")) == Farmer.GetMesh(), TEXT("the engine didn't accept the binding")));
		}
	};
}

#endif
