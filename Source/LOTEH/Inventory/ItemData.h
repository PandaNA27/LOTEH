// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PillTypes.h"
#include "ItemData.generated.h"

UENUM(BlueprintType)
enum class EItemEffect : uint8
{
	None,
	BloodClotting,
	BloodRecovery,
	BoostImmunity,
	BoostVitality,
	CalmsMind,
	ClearInternalHeat,
	CombatsFatigue,
	Detoxify,
	DispelsCold,
	DrainsDampness,
	GeneratesBodyFluids,
	MenstrualRegulation,
	NourishesHeart,
	NourishesLiverAndKisneys,
	NourishesLungs,
	Poison,
	PromotesUrination,
	ReducesSwelling,
	RegenerateFlesh,
	RelievesNauseaAndVomiting,
	RelievesPain,
	RelievesThirst,
	ReplenishQiEnergy,
	ResistsAging,
	RestoreBlackHair,
	RestoreQiFlow,
	SoothesThroat,
	StabiliseSoul,
	StrengthenTendonsAndBones,
	StrengthensSpleen,
	StopsDiarrhoea
};

UENUM(BlueprintType)
enum class EItemRarity : uint8
{
	Common,
	Rare,
	Legendary
};

UCLASS()
class LOTEH_API UItemData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName ItemID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<EItemEffect> Effects;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemRarity Rarity = EItemRarity::Common;

	// Spirit stones for ONE bundle (see PriceBundleSize)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Price", meta = (ClampMin = "0"))
	int32 Price = 0;

	// Pieces in one bundle. 
	// 1 = sold per piece (1 piece = Price stones).
	// 4 = Price stones buy 4 pieces, e.g. Red Date: Price=1, PriceBundleSize=4
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Price", meta = (ClampMin = "1"))
	int32 PriceBundleSize = 1;

	// Pieces in one bundle, never below 1 (use this instead of reading PriceBundleSize)
	UFUNCTION(BlueprintPure, Category = "Item")
	int32 GetBundleSize() const { return FMath::Max(1, PriceBundleSize); }

	// True if several pieces share one price: the UI then shows "x4" next to the price
	UFUNCTION(BlueprintPure, Category = "Item")
	bool IsSoldInBundles() const { return GetBundleSize() > 1; }

	// Price per piece, used by pill price calculation
	UFUNCTION(BlueprintPure, Category = "Item")
	float GetUnitPrice() const
	{
		return static_cast<float>(Price) / GetBundleSize();
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UTexture2D* Icon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World Mesh")
	UStaticMesh* WorldMeshSmall = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World Mesh")
	UStaticMesh* WorldMeshMedium = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World Mesh")
	UStaticMesh* WorldMeshLarge = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FLinearColor PowderColor = FLinearColor::White;

	UFUNCTION(BlueprintPure, Category = "World Mesh")
	UStaticMesh* GetMeshForQuantity(int32 InQuantity) const
	{
		if (InQuantity >= 7)
			return WorldMeshLarge ? WorldMeshLarge : WorldMeshMedium;

		if (InQuantity >= 4)
			return WorldMeshMedium ? WorldMeshMedium : WorldMeshSmall;

		return WorldMeshSmall;
	}

	UFUNCTION(BlueprintPure, Category = "Item")
	FText GetEffectsAsText() const
	{
		FString Result;

		for (int32 i = 0; i < Effects.Num(); i++)
		{
			if (i > 0)
				Result += TEXT(", ");

			Result += UEnum::GetDisplayValueAsText(Effects[i]).ToString();
		}

		return FText::FromString(Result);
	}

	// ===== Pill Condtion =====
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText FlavourName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	EPillSideEffect SideEffect = EPillSideEffect::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 SingleIngredientSideEffectThreshold = 5;
};